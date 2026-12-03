#!/usr/bin/env python3
"""Fetch and score recent portfolio news for Deeper analysis."""

import csv
import hashlib
import json
import os
import re
import sys
import tempfile
import time
import urllib.parse
import xml.etree.ElementTree as ET
from concurrent.futures import ThreadPoolExecutor
from datetime import datetime, timezone
from email.utils import parsedate_to_datetime
from pathlib import Path

import requests

try:
    from transformers import pipeline
    from transformers import logging as tf_logging
    tf_logging.set_verbosity_error()
except Exception:
    pipeline = None

PROJECT_DIR = Path(__file__).resolve().parent
DEFAULT_CONFIG = PROJECT_DIR / "config" / "news_config.json"
POSITIVE = ("buy", "buying", "upgrade", "beat", "gain", "surge", "rally", "profit", "strong", "positive", "outperform")
NEGATIVE = ("sell", "sold", "downgrade", "miss", "loss", "drop", "decline", "fall", "fraud", "investigation", "weak", "negative", "underperform")
MINIMUM_ARTICLE_COUNT = 2
SYMBOL_NEWS_CACHE_TTL_SECONDS = 900
SYMBOL_NEWS_CACHE_MAX_AGE_SECONDS = 30 * 24 * 60 * 60
SYMBOL_NEWS_CACHE_MAX_ARTICLES = 100
SYMBOL_NEWS_CACHE_MAX_BYTES = 1_000_000
NEWS_FETCH_WORKERS = 4


def load_config():
    config_path = DEFAULT_CONFIG
    if not config_path.exists():
        raise FileNotFoundError(f"Missing config: {config_path}")
    with config_path.open() as stream:
        return json.load(stream)


def safe_json_response(response):
    try:
        return response.json()
    except ValueError:
        return None


def _published_datetime(published_time):
    if published_time is None or isinstance(published_time, bool):
        return None
    try:
        if isinstance(published_time, (int, float)):
            timestamp = float(published_time)
            if timestamp > 10_000_000_000:
                timestamp /= 1000
            return datetime.fromtimestamp(timestamp, timezone.utc)
        value = str(published_time).strip()
        if not value:
            return None
        try:
            timestamp = float(value)
            if timestamp > 10_000_000_000:
                timestamp /= 1000
            return datetime.fromtimestamp(timestamp, timezone.utc)
        except ValueError:
            pass
        try:
            parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
        except ValueError:
            parsed = parsedate_to_datetime(value)
        return parsed.replace(tzinfo=timezone.utc) if parsed.tzinfo is None else parsed.astimezone(timezone.utc)
    except (OverflowError, OSError, TypeError, ValueError):
        return None


def api_news(query, config, after_published_time=None):
    headers = {"User-Agent": "baran-capital-view-stock-alert/1.11"}
    after = _published_datetime(after_published_time)
    for entry in config.get("api_keys", [])[:3]:
        endpoint = entry.get("endpoint")
        if not endpoint:
            continue
        key = os.environ.get(entry.get("env", ""), "")
        if not key:
            continue
        params = {"q": query, entry.get("param", "apiKey"): key}
        if "newsapi.org" in endpoint:
            params.update(pageSize=20, sortBy="publishedAt")
            if after:
                params["from"] = after.strftime("%Y-%m-%dT%H:%M:%SZ")
        elif "gnews.io" in endpoint:
            params.update(lang="en", max=10)
            if after:
                params["from"] = after.isoformat(timespec="seconds").replace("+00:00", "Z")
        request_headers = {**headers, **entry.get("headers", {})}
        try:
            response = requests.get(endpoint, params=params, headers=request_headers, timeout=10)
            data = safe_json_response(response)
        except (requests.RequestException, ValueError):
            continue
        if response.ok and isinstance(data, dict) and data.get("articles"):
            return data
    return None


def rss_news(query, after_published_time=None):
    after = _published_datetime(after_published_time)
    if after:
        query = f"{query} after:{after.date().isoformat()}"
    try:
        response = requests.get(
            "https://news.google.com/rss/search",
            params={"q": query, "hl": "en-IN", "gl": "IN", "ceid": "IN:en"},
            headers={"User-Agent": "baran-capital-view-stock-alert/1.11"}, timeout=10)
        response.raise_for_status()
        root = ET.fromstring(response.content)
    except (requests.RequestException, ET.ParseError):
        return []
    return [{"title": item.findtext("title", ""),
             "description": item.findtext("description", ""),
             "url": item.findtext("link", ""),
             "publishedAt": item.findtext("pubDate", "")}
            for item in root.findall("./channel/item")[:10]]


def _normalized_company_name(name):
    return " ".join(name.split()).casefold()


def _symbol_news_cache_directory():
    if os.name == "nt":
        base = Path(os.environ.get("LOCALAPPDATA", Path.home() / "AppData" / "Local"))
    else:
        base = Path(os.environ.get("XDG_CACHE_HOME", Path.home() / ".cache")).expanduser()
    directory = base / "PortfolioSense" / "deeper-analysis"
    directory.mkdir(parents=True, mode=0o700, exist_ok=True)
    if os.name != "nt":
        directory.chmod(0o700)
    return directory


def _symbol_news_cache_path(cache_directory, symbol):
    digest = hashlib.sha256(symbol.upper().encode("utf-8")).hexdigest()
    return cache_directory / f"{digest}.json"


def _read_symbol_news_cache(path):
    try:
        if path.stat().st_size > SYMBOL_NEWS_CACHE_MAX_BYTES:
            raise ValueError("cache entry exceeds the size limit")
        with path.open(encoding="utf-8") as stream:
            entry = json.load(stream)
        if not isinstance(entry, dict):
            raise ValueError("cache entry is not an object")
        if not isinstance(entry.get("articles"), list):
            raise ValueError("cache entry has no article list")
        return entry
    except FileNotFoundError:
        return None
    except (OSError, ValueError) as error:
        print(f"Unable to read a Deeper Analysis news cache entry: {error}", file=sys.stderr)
        return None


def _write_symbol_news_cache(path, entry):
    temporary_path = None
    try:
        with tempfile.NamedTemporaryFile(
                mode="w", encoding="utf-8", dir=path.parent,
                prefix=f".{path.stem}.", suffix=".tmp", delete=False) as stream:
            temporary_path = Path(stream.name)
            json.dump(entry, stream, separators=(",", ":"))
        os.replace(temporary_path, path)
    except (OSError, TypeError, ValueError) as error:
        print(f"Unable to write a Deeper Analysis news cache entry: {error}", file=sys.stderr)
        if temporary_path is not None:
            try:
                temporary_path.unlink()
            except FileNotFoundError:
                pass
            except OSError as cleanup_error:
                print(f"Unable to clean up a temporary news cache entry: {cleanup_error}",
                      file=sys.stderr)


def _article_publication_time(article):
    for key in ("published_time", "publishedAt", "published_at", "pubDate", "date"):
        published = _published_datetime(article.get(key))
        if published:
            return int(published.timestamp() * 1000)
    return 0


def _article_cache_identity(article):
    url = str(article.get("url", article.get("link", ""))).strip()
    if url:
        try:
            parsed = urllib.parse.urlsplit(url)
            query = [
                (key, value) for key, value in urllib.parse.parse_qsl(parsed.query)
                if not key.lower().startswith("utm_")
                and key.lower() not in {"gclid", "fbclid"}
            ]
            return urllib.parse.urlunsplit((
                parsed.scheme.lower(), parsed.netloc.lower().removeprefix("www."),
                parsed.path.rstrip("/"), urllib.parse.urlencode(sorted(query)), ""))
        except ValueError:
            return url.lower()
    return re.sub(r"[^a-z0-9]+", " ", str(article.get("title", "")).lower()).strip()


def _merge_articles_by_publication_time(previous, incoming, now):
    cutoff = (now - SYMBOL_NEWS_CACHE_MAX_AGE_SECONDS) * 1000
    merged = {}
    for article in previous + incoming:
        if not isinstance(article, dict):
            continue
        normalized = dict(article)
        published_time = _article_publication_time(normalized)
        if published_time and published_time < cutoff:
            continue
        if published_time:
            normalized["published_time"] = published_time
        identity = _article_cache_identity(normalized)
        if not identity:
            continue
        merged[(published_time, identity)] = normalized
    articles = sorted(
        merged.values(),
        key=lambda article: _article_publication_time(article),
        reverse=True,
    )
    return articles[:SYMBOL_NEWS_CACHE_MAX_ARTICLES]


def _latest_article_publication_time(articles):
    times = [_article_publication_time(article) for article in articles]
    return max(times, default=0) or None


def _get_symbol_news(symbol, name, config, suffix, cache_directory, now=None):
    symbol = symbol.strip().upper()
    name = " ".join(name.split())
    name_key = _normalized_company_name(name)
    query_suffix = config.get("query_suffix", "").strip()
    current_time = time.time() if now is None else now
    cache_path = _symbol_news_cache_path(cache_directory, symbol) if cache_directory else None
    cached = _read_symbol_news_cache(cache_path) if cache_path else None
    matches_identity = (
        cached is not None
        and cached.get("symbol") == symbol
        and cached.get("company_name_key") == name_key
        and cached.get("query_suffix") == query_suffix
    )
    previous = cached.get("articles", []) if matches_identity else []
    if matches_identity:
        previous = _merge_articles_by_publication_time(previous, [], current_time)
        checked_at = cached.get("checked_at")
        if (isinstance(checked_at, (int, float)) and
                0 <= current_time - checked_at < SYMBOL_NEWS_CACHE_TTL_SECONDS):
            return previous

    identity = f"{name} {symbol}" if name else symbol
    query = f"{identity} India stock{suffix}"
    latest_published = _latest_article_publication_time(previous)
    data = api_news(query, config, latest_published)
    articles = data.get("articles", []) if data else []
    if not articles:
        articles = rss_news(query, latest_published)
    articles = _merge_articles_by_publication_time(
        previous, deduplicate_articles(articles), current_time)
    if cache_path:
        _write_symbol_news_cache(cache_path, {
            "symbol": symbol,
            "company_name_key": name_key,
            "query_suffix": query_suffix,
            "checked_at": current_time,
            "articles": articles,
        })
    return articles


def deduplicate_articles(articles):
    unique = []
    seen_titles = set()
    seen_urls = set()
    for article in articles:
        if not isinstance(article, dict):
            continue
        title = str(article.get("title", "")).strip()
        title_key = re.sub(r"[^a-z0-9]+", " ", title.lower()).strip()
        raw_url = str(article.get("url", article.get("link", ""))).strip()
        url_key = ""
        if raw_url:
            try:
                parsed = urllib.parse.urlsplit(raw_url)
                query = [
                    (key, value) for key, value in urllib.parse.parse_qsl(parsed.query)
                    if not key.lower().startswith("utm_")
                    and key.lower() not in {"gclid", "fbclid"}
                ]
                url_key = urllib.parse.urlunsplit((
                    parsed.scheme.lower(),
                    parsed.netloc.lower().removeprefix("www."),
                    parsed.path.rstrip("/"),
                    urllib.parse.urlencode(sorted(query)),
                    "",
                ))
            except ValueError:
                url_key = raw_url.lower()
        if ((title_key and title_key in seen_titles) or
                (url_key and url_key in seen_urls)):
            continue
        if title_key:
            seen_titles.add(title_key)
        if url_key:
            seen_urls.add(url_key)
        unique.append(article)
    return unique


def _keyword_score(texts):
    positive = sum(word in text.lower() for text in texts for word in POSITIVE)
    negative = sum(word in text.lower() for text in texts for word in NEGATIVE)
    total = positive + negative
    return (positive - negative) / total if total else 0.0


def _display_label(label):
    return {
        "positive": "Positive signal - review",
        "negative": "Risk alert - review",
        "neutral": "Neutral news",
        "insufficient_evidence": "Neutral news - evidence limited",
        "no_news": "No recent news",
    }.get(label, "Neutral news")


def _article_sources(articles):
    sources = set()
    for article in articles:
        source = article.get("source", "")
        if isinstance(source, dict):
            source = source.get("name", "")
        source = str(source).strip()
        if not source:
            url = str(article.get("url", article.get("link", ""))).strip()
            try:
                source = urllib.parse.urlsplit(url).hostname or ""
            except ValueError:
                source = ""
        if source:
            sources.add(source[:120])
    return sorted(sources)


def analyze_articles(texts, model=None, keyword_source="keyword"):
    texts = [text.strip() for text in texts if text and text.strip()]
    if not texts:
        return {
            "recommendation": "No recent news",
            "label": "no_news",
            "display_label": _display_label("no_news"),
            "sentiment_score": 0.0,
            "article_count": 0,
            "source": "none",
        }

    scores = []
    source = keyword_source
    fallback_reason = (
        "model_initialization_failed"
        if model is None and keyword_source == "keyword-fallback"
        else ""
    )
    if model:
        for text in texts:
            try:
                result = model(text[:512])[0]
                score = float(result["score"])
                if not 0.0 <= score <= 1.0 or result["label"] not in {"POSITIVE", "NEGATIVE"}:
                    raise ValueError("invalid sentiment model response")
                scores.append(-score if result["label"] == "NEGATIVE" else score)
            except Exception:
                scores.clear()
                source = "keyword-fallback"
                fallback_reason = "model_inference_failed"
                break
        if scores and len(scores) != len(texts):
            scores.clear()
            source = "keyword-fallback"

    if not scores:
        scores = [_keyword_score(texts)]
        if source == "keyword-fallback" and model is None:
            source = keyword_source

    average = sum(scores) / len(scores)
    if len(texts) < MINIMUM_ARTICLE_COUNT:
        return {
            "recommendation": "Neutral news",
            "label": "insufficient_evidence",
            "display_label": _display_label("insufficient_evidence"),
            "sentiment_score": average,
            "article_count": len(texts),
            "source": source,
            "fallback_reason": fallback_reason,
        }
    if average >= .55:
        recommendation, label = "invest more", "positive"
    elif average >= .30:
        recommendation, label = "going good", "positive"
    elif average <= -.30:
        recommendation, label = "sell it off", "negative"
    else:
        recommendation, label = "Neutral news", "neutral"
    return {
        "recommendation": recommendation,
        "label": label,
        "display_label": _display_label(label),
        "sentiment_score": average,
        "article_count": len(texts),
        "source": source,
        "fallback_reason": fallback_reason,
    }


def recommendation(texts, model=None):
    return analyze_articles(texts, model)["recommendation"]


def resolve_input_path(raw_path):
    path = Path(raw_path).expanduser()
    candidates = [path]
    if not path.is_absolute():
        candidates.append(PROJECT_DIR / path)
        candidates.append(Path.cwd() / path)
    for candidate in candidates:
        if candidate.exists():
            return candidate.resolve()
    return path.resolve() if path.is_absolute() else (PROJECT_DIR / path).resolve()


def main():
    if len(sys.argv) < 3:
        print("Usage: stock_alert_nlp.py stocks.csv output.csv")
        return 2
    input_path, output_path = map(Path, sys.argv[1:3])
    input_path = resolve_input_path(input_path)
    output_path = output_path if output_path.is_absolute() else (PROJECT_DIR / output_path).resolve()
    if not input_path.exists():
        print(f"Input file not found: {input_path}", file=sys.stderr)
        return 2
    config = load_config()
    suffix = config.get("query_suffix", "").strip()
    suffix = f" ({suffix})" if suffix else ""
    fast = "--fast" in sys.argv
    model = None
    keyword_source = "keyword"
    if pipeline and not fast:
        try:
            model = pipeline("sentiment-analysis", model="distilbert/distilbert-base-uncased-finetuned-sst-2-english")
        except Exception:
            keyword_source = "keyword-fallback"
    with input_path.open(newline="") as stream:
        rows = [(row[0].strip(), row[1].strip() if len(row) > 1 else "")
                for row in csv.reader(stream) if row and row[0].strip().lower() != "symbol"]
    json_mode = "--json" in sys.argv
    verbose = "--verbose" in sys.argv
    results = []
    try:
        cache_directory = _symbol_news_cache_directory()
    except (OSError, ValueError) as error:
        print(f"Unable to initialize the Deeper Analysis news cache: {error}",
              file=sys.stderr)
        cache_directory = None
    output_path.parent.mkdir(parents=True, exist_ok=True)
    with output_path.open("w", newline="") as stream:
        writer = None if json_mode else csv.writer(stream)
        if writer: writer.writerow(["symbol", "name", "recommendation"])
        def fetch_symbol_news(row):
            return _get_symbol_news(
                row[0], row[1], config, suffix, cache_directory)

        with ThreadPoolExecutor(
                max_workers=max(1, min(NEWS_FETCH_WORKERS, len(rows)))) as executor:
            for (symbol, name), articles in zip(
                    rows, executor.map(fetch_symbol_news, rows)):
                identity = f"{name} {symbol}" if name else symbol
                texts = [". ".join(
                    str(article.get(key, "")) for key in ("title", "description")
                    if article.get(key)) for article in articles]
                analysis = analyze_articles(texts, model, keyword_source)
                result = analysis["recommendation"]
                if verbose: print(f"DEBUG:{symbol} articles={len(articles)}")
                if json_mode:
                    results.append({
                        "symbol": symbol,
                        "name": name,
                        **analysis,
                        "article_sources": _article_sources(articles),
                        "articles": articles,
                    })
                else:
                    writer.writerow([symbol, name, result])
                print(symbol, identity, result)
    if json_mode:
        output_path.write_text(json.dumps(results, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
