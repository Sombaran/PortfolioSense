#!/usr/bin/env python3
"""Fetch and score recent portfolio news for Deeper analysis."""

import csv
import json
import os
import re
import sys
import urllib.parse
import xml.etree.ElementTree as ET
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


def api_news(query, config):
    headers = {"User-Agent": "baran-capital-view-stock-alert/1.11"}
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
        elif "gnews.io" in endpoint:
            params.update(lang="en", max=10)
        request_headers = {**headers, **entry.get("headers", {})}
        try:
            response = requests.get(endpoint, params=params, headers=request_headers, timeout=10)
            data = safe_json_response(response)
        except (requests.RequestException, ValueError):
            continue
        if response.ok and isinstance(data, dict) and data.get("articles"):
            return data
    return None


def rss_news(query):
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
             "url": item.findtext("link", "")} for item in root.findall("./channel/item")[:10]]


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
    output_path.parent.mkdir(parents=True, exist_ok=True)
    with output_path.open("w", newline="") as stream:
        writer = None if json_mode else csv.writer(stream)
        if writer: writer.writerow(["symbol", "name", "recommendation"])
        for symbol, name in rows:
            identity = name or symbol
            query = f"{identity} {symbol} India stock{suffix}" if name else f"{symbol} India stock{suffix}"
            data = api_news(query, config)
            articles = data.get("articles", []) if data else []
            if not articles:
                articles = rss_news(query)
            articles = deduplicate_articles(articles)
            texts = [". ".join(str(article.get(key, "")) for key in ("title", "description") if article.get(key)) for article in articles]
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
