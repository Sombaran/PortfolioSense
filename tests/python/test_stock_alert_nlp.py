import csv
import json
import threading
from datetime import datetime, timezone
from pathlib import Path

import pytest

import stock_alert_nlp


@pytest.fixture
def sample_rows(tmp_path):
    input_path = tmp_path / "stocks.csv"
    input_path.write_text("symbol,name\nRELIANCE,Reliance Industries\nTCS,Tata Consultancy Services\n")
    return input_path


def test_load_config_reads_expected_values():
    config = stock_alert_nlp.load_config()
    assert isinstance(config, dict)
    assert "api_keys" in config


def test_recommendation_uses_sentiment_logic():
    assert stock_alert_nlp.recommendation(["profit rises strongly", "growth beats estimates"]) == "invest more"
    assert stock_alert_nlp.recommendation(
        ["drop in margins and losses", "earnings fall this quarter"]) == "sell it off"
    assert stock_alert_nlp.recommendation(["market update", "company note"]) == "Neutral news"


def test_recommendation_uses_model_scores_when_available():
    class FakeModel:
        def __call__(self, text):
            return [{"label": "POSITIVE", "score": 0.90}]

    assert stock_alert_nlp.recommendation(
        ["the company reports stable results", "the company reports growth"],
        FakeModel(),
    ) == "invest more"


def test_deduplicates_syndicated_articles_and_requires_two_unique_items():
    articles = [
        {"title": "Company reports strong profit", "url": "https://news.example/story?utm_source=a"},
        {"title": "Company reports strong profit", "url": "https://other.example/story"},
    ]
    unique = stock_alert_nlp.deduplicate_articles(articles)
    assert len(unique) == 1

    limited = stock_alert_nlp.analyze_articles(
        ["Company reports strong profit"], None)
    assert limited["recommendation"] == "Neutral news"
    assert limited["label"] == "insufficient_evidence"
    assert limited["article_count"] == 1
    assert limited["display_label"] == "Neutral news - evidence limited"
    no_news = stock_alert_nlp.analyze_articles([], None)
    neutral = stock_alert_nlp.analyze_articles(["market update", "company note"], None)
    assert no_news["display_label"] == "No recent news"
    assert neutral["display_label"] == "Neutral news"


def test_analysis_returns_score_label_count_and_source():
    analysis = stock_alert_nlp.analyze_articles(
        ["profit beats estimates", "strong profit growth"], None)
    assert analysis["sentiment_score"] == 1.0
    assert analysis["label"] == "positive"
    assert analysis["article_count"] == 2
    assert analysis["source"] == "keyword"
    assert analysis["display_label"] == "Positive signal - review"


def test_resolve_input_path_prefers_existing_project_file():
    project_dir = Path(stock_alert_nlp.PROJECT_DIR)
    candidate = project_dir / "config" / "holding.csv"
    resolved = stock_alert_nlp.resolve_input_path("config/holding.csv")
    assert resolved == candidate.resolve()


def test_safe_json_response_handles_invalid_payload():
    class FakeResponse:
        def json(self):
            raise ValueError("bad json")

    assert stock_alert_nlp.safe_json_response(FakeResponse()) is None


def test_api_news_returns_first_valid_provider_payload(monkeypatch):
    class FakeResponse:
        def __init__(self, payload):
            self._payload = payload
            self.ok = True

        def json(self):
            return self._payload

    def fake_get(url, params=None, headers=None, timeout=None):
        return FakeResponse({"articles": [{"title": "India growth story", "description": "profit rises"}]})

    monkeypatch.setattr(stock_alert_nlp.requests, "get", fake_get)
    monkeypatch.setenv("NEWSAPI_KEY", "demo-key")

    result = stock_alert_nlp.api_news("RELIANCE India stock", stock_alert_nlp.load_config())
    assert result is not None
    assert result["articles"][0]["title"] == "India growth story"


def test_api_news_requests_articles_after_cached_publication_time(monkeypatch):
    seen_params = []

    class FakeResponse:
        ok = True

        def json(self):
            return {"articles": [{"title": "New market update"}]}

    def fake_get(url, params=None, headers=None, timeout=None):
        seen_params.append(params)
        return FakeResponse()

    monkeypatch.setattr(stock_alert_nlp.requests, "get", fake_get)
    monkeypatch.setenv("NEWSAPI_KEY", "demo-key")
    timestamp = int(datetime(2024, 1, 2, tzinfo=timezone.utc).timestamp() * 1000)
    config = {"api_keys": [{
        "endpoint": "https://newsapi.org/v2/everything",
        "method": "query",
        "param": "apiKey",
        "env": "NEWSAPI_KEY",
    }]}

    stock_alert_nlp.api_news("Reliance RELIANCE", config, timestamp)

    assert seen_params[0]["from"] == "2024-01-02T00:00:00Z"


def test_rss_news_handles_parse_error(monkeypatch):
    def fake_get(url, params=None, headers=None, timeout=None):
        raise stock_alert_nlp.requests.RequestException("no network")

    monkeypatch.setattr(stock_alert_nlp.requests, "get", fake_get)
    assert stock_alert_nlp.rss_news("RELIANCE") == []


def test_symbol_news_cache_reuses_unchanged_identity_and_merges_new_publications(
        tmp_path, monkeypatch):
    now = 1_700_000_000
    first_published = datetime.fromtimestamp(now - 600, timezone.utc).isoformat()
    second_published = datetime.fromtimestamp(now + 600, timezone.utc).isoformat()
    calls = []

    def fake_api_news(query, config, after_published_time=None):
        calls.append((query, after_published_time))
        if len(calls) == 1:
            return {"articles": [{
                "title": "First company update",
                "url": "https://news.example/first",
                "publishedAt": first_published,
            }]}
        if len(calls) == 2:
            return {"articles": [{
                "title": "Second company update",
                "url": "https://news.example/second",
                "publishedAt": second_published,
            }]}
        return {"articles": []}

    monkeypatch.setattr(stock_alert_nlp, "api_news", fake_api_news)
    monkeypatch.setattr(stock_alert_nlp, "rss_news", lambda query, after=None: [])
    cache_directory = tmp_path / "news-cache"
    cache_directory.mkdir()
    config = {"query_suffix": "India stock"}

    first = stock_alert_nlp._get_symbol_news(
        "RELIANCE", "Reliance Industries", config, "", cache_directory, now)
    cached = stock_alert_nlp._get_symbol_news(
        "RELIANCE", "reliance industries", config, "", cache_directory, now + 60)
    refreshed = stock_alert_nlp._get_symbol_news(
        "RELIANCE", "Reliance Industries", config, "", cache_directory,
        now + stock_alert_nlp.SYMBOL_NEWS_CACHE_TTL_SECONDS + 1)
    changed_name = stock_alert_nlp._get_symbol_news(
        "RELIANCE", "Reliance New Company", config, "", cache_directory,
        now + stock_alert_nlp.SYMBOL_NEWS_CACHE_TTL_SECONDS + 2)

    assert "Reliance Industries RELIANCE" in calls[0][0]
    assert calls[0][1] is None
    assert len(calls) == 3
    assert calls[1][1] == int(datetime.fromisoformat(first_published).timestamp() * 1000)
    assert len(first) == len(cached) == 1
    assert len(refreshed) == 2
    assert changed_name == []
    assert "Reliance New Company RELIANCE" in calls[2][0]
    assert calls[2][1] is None


def test_cache_keeps_distinct_articles_with_the_same_publication_time():
    now = 1_700_000_000
    published = datetime.fromtimestamp(now - 60, timezone.utc).isoformat()
    articles = [
        {"title": "Company update one", "url": "https://news.example/one",
         "publishedAt": published},
        {"title": "Company update two", "url": "https://news.example/two",
         "publishedAt": published},
    ]

    merged = stock_alert_nlp._merge_articles_by_publication_time([], articles, now)

    assert len(merged) == 2
    assert {article["url"] for article in merged} == {
        "https://news.example/one", "https://news.example/two"}


def test_main_writes_csv_output(sample_rows, tmp_path, monkeypatch):
    output = tmp_path / "output.csv"
    import sys

    queries = []

    def fake_api_news(query, config, after_published_time=None):
        queries.append(query)
        return {"articles": []}

    monkeypatch.setattr(stock_alert_nlp, "api_news", fake_api_news)
    monkeypatch.setattr(stock_alert_nlp, "rss_news", lambda query, after=None: [])
    cache_directory = tmp_path / "cache"
    cache_directory.mkdir()
    monkeypatch.setattr(
        stock_alert_nlp, "_symbol_news_cache_directory", lambda: cache_directory)

    original_argv = sys.argv[:]
    sys.argv = [
        "stock_alert_nlp.py",
        str(sample_rows),
        str(output),
        "--fast",
    ]
    try:
        exit_code = stock_alert_nlp.main()
    finally:
        sys.argv = original_argv

    assert exit_code == 0
    assert output.exists()
    with output.open(newline="") as handle:
        rows = list(csv.reader(handle))
    assert rows[0] == ["symbol", "name", "recommendation"]
    assert len(rows) >= 2
    assert rows[1][2] in {"No recent news", "Neutral news"}
    assert any("Reliance Industries RELIANCE" in query for query in queries)
    assert any("Tata Consultancy Services TCS" in query for query in queries)


def test_main_fetches_symbols_concurrently(sample_rows, tmp_path, monkeypatch):
    import sys

    barrier = threading.Barrier(2)

    def concurrent_api_news(query, config, after_published_time=None):
        barrier.wait(timeout=3)
        return {"articles": []}

    monkeypatch.setattr(stock_alert_nlp, "api_news", concurrent_api_news)
    monkeypatch.setattr(stock_alert_nlp, "rss_news", lambda query, after=None: [])
    cache_directory = tmp_path / "cache"
    cache_directory.mkdir()
    monkeypatch.setattr(
        stock_alert_nlp, "_symbol_news_cache_directory", lambda: cache_directory)
    output = tmp_path / "parallel.csv"
    original_argv = sys.argv[:]
    sys.argv = ["stock_alert_nlp.py", str(sample_rows), str(output), "--fast"]
    try:
        assert stock_alert_nlp.main() == 0
    finally:
        sys.argv = original_argv
