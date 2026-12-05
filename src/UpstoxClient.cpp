#include "UpstoxClient.hpp"

#include "SecureUtils.hpp"
#include "Logger.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <map>
#include <utility>
#include <set>

namespace folio {

using nlohmann::json;

namespace {

// Best-effort numeric parsing: the Upstox payload can occasionally deliver
// numeric fields as JSON strings ("0"), so accept both without failing.
double asDouble(const json& j, const char* key, double fallback = 0.0) {
    auto it = j.find(key);
    if (it == j.end() || it->is_null()) return fallback;
    if (it->is_number()) return it->get<double>();
    if (it->is_string()) {
        try { return std::stod(it->get<std::string>()); }
        catch (...) { return fallback; }
    }
    return fallback;
}

std::optional<double> asOptionalDouble(const json& j, const char* key) {
    auto it = j.find(key);
    if (it == j.end() || it->is_null()) return std::nullopt;
    if (it->is_number()) {
        const double value = it->get<double>();
        return std::isfinite(value) ? std::optional<double>(value) : std::nullopt;
    }
    if (it->is_string()) {
        try {
            const std::string text = it->get<std::string>();
            std::size_t parsed = 0;
            const double value = std::stod(text, &parsed);
            if (parsed == text.size() && std::isfinite(value)) return value;
        } catch (const std::exception&) {
        }
    }
    return std::nullopt;
}

long asLong(const json& j, const char* key, long fallback = 0) {
    auto it = j.find(key);
    if (it == j.end() || it->is_null()) return fallback;
    if (it->is_number_integer()) return it->get<long>();
    if (it->is_number()) return static_cast<long>(it->get<double>());
    if (it->is_string()) {
        try { return std::stol(it->get<std::string>()); }
        catch (...) { return fallback; }
    }
    return fallback;
}

std::string asString(const json& j, const char* key, const std::string& fb = {}) {
    auto it = j.find(key);
    if (it == j.end() || it->is_null()) return fb;
    if (it->is_string()) return it->get<std::string>();
    return it->dump();
}

std::optional<double> candleValue(const json& value) {
    if (value.is_number()) {
        const double parsed = value.get<double>();
        return std::isfinite(parsed) ? std::optional<double>(parsed) : std::nullopt;
    }
    if (!value.is_string()) return std::nullopt;
    try {
        const std::string text = value.get<std::string>();
        std::size_t parsedLength = 0;
        const double parsed = std::stod(text, &parsedLength);
        if (parsedLength == text.size() && std::isfinite(parsed)) return parsed;
    } catch (const std::exception&) {
    }
    return std::nullopt;
}

std::string istDate(std::chrono::system_clock::time_point time) {
    const auto istTime = time + std::chrono::hours(5) + std::chrono::minutes(30);
    const std::time_t timestamp = std::chrono::system_clock::to_time_t(istTime);
    std::tm date{};
#ifdef _WIN32
    if (gmtime_s(&date, &timestamp) != 0) return {};
#else
    if (!gmtime_r(&timestamp, &date)) return {};
#endif
    std::ostringstream output;
    output << std::put_time(&date, "%Y-%m-%d");
    return output.str();
}

Position parseOne(const json& j) {
    Position p;
    p.exchange        = asString(j, "exchange");
    // Upstox has shipped both spellings across API versions.
    p.tradingSymbol   = asString(j, "trading_symbol",
                        asString(j, "tradingsymbol"));
    p.companyName     = asString(j, "company_name");
    p.instrumentToken = asString(j, "instrument_token");
    p.product         = asString(j, "product");

    p.quantity          = asLong(j, "quantity");
    p.overnightQuantity = asLong(j, "overnight_quantity");
    p.dayBuyQuantity    = asLong(j, "day_buy_quantity");
    p.daySellQuantity   = asLong(j, "day_sell_quantity");

    p.averagePrice = asDouble(j, "average_price");
    p.lastPrice    = asDouble(j, "last_price");
    p.closePrice   = asDouble(j, "close_price");
    if (const auto dayChange = asOptionalDouble(j, "day_change")) {
        p.reportedDayChange = *dayChange;
        p.hasReportedDayChange = true;
    }
    p.buyPrice     = asDouble(j, "buy_price");
    p.sellPrice    = asDouble(j, "sell_price");
    p.buyValue     = asDouble(j, "buy_value");
    p.sellValue    = asDouble(j, "sell_value");

    p.unrealised = asDouble(j, "unrealised");
    p.realised   = asDouble(j, "realised");
    p.pnl        = asDouble(j, "pnl");
    p.currentValue = asDouble(j, "current_value");
    if (std::fabs(p.currentValue) <= 0.0) p.currentValue = asDouble(j, "market_value");
    p.value = asDouble(j, "value");
    if (std::fabs(p.value) <= 0.0 && std::fabs(p.currentValue) > 0.0) p.value = p.currentValue;

    p.multiplier = static_cast<int>(asLong(j, "multiplier", 1));
    if (p.multiplier == 0) p.multiplier = 1;
    return p;
}

} // namespace

UpstoxClient::UpstoxClient(std::string accessToken, std::string baseUrl,
                           std::string accessTokenFile)
    : accessToken_(std::move(accessToken)),
      accessTokenFile_(std::move(accessTokenFile)),
      baseUrl_(std::move(baseUrl)) {
    if (accessTokenFile_.empty()) return;
    std::string fileToken;
    std::string error;
    if (security::readAccessTokenFromEnvFile(accessTokenFile_, fileToken, error) &&
        fileToken == accessToken_) {
        reloadAccessTokenFile_ = true;
    } else if (!error.empty()) {
        lastTokenFileError_ = error;
        FOLIO_LOG_WARNING("Live Upstox token reload is disabled: " + error);
    }
}

std::string UpstoxClient::currentAccessToken() const {
    std::lock_guard<std::mutex> lock(accessTokenMutex_);
    if (!reloadAccessTokenFile_) return accessToken_;

    std::string fileToken;
    std::string error;
    if (security::readAccessTokenFromEnvFile(accessTokenFile_, fileToken, error)) {
        lastTokenFileError_.clear();
        if (fileToken != accessToken_) {
            accessToken_ = std::move(fileToken);
            FOLIO_LOG_INFO("Reloaded Upstox access token from the protected credential file");
        }
    } else if (error != lastTokenFileError_) {
        lastTokenFileError_ = error;
        FOLIO_LOG_WARNING("Could not reload Upstox access token: " + error);
    }
    return accessToken_;
}

PositionsResult UpstoxClient::getPositions(long timeoutSeconds,
                                           int maxTransportAttempts) const {
    PositionsResult out;
    FOLIO_LOG_DEBUG("Fetching Upstox positions");
    const std::string url = baseUrl_ + "/v2/portfolio/short-term-positions";

    const std::map<std::string, std::string> headers = {
        {"Accept",        "application/json"},
        {"Api-Version",   "2.0"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };

    const HttpResponse resp = http_.get(url, headers, timeoutSeconds,
                                        maxTransportAttempts);
    out.httpStatus = resp.statusCode;
    out.rawBody    = resp.body;

    if (!resp.error.empty()) {
        out.error = "network error: " + resp.error;
        return out;
    }
    if (!resp.ok()) {
        out.error = "HTTP " + std::to_string(resp.statusCode) + " from Upstox";
        return out;
    }

    try {
        const json j = json::parse(resp.body);
        const std::string status = j.value("status", "");
        if (status != "success") {
            out.error = "Upstox status='" + status + "'";
            return out;
        }
        auto it = j.find("data");
        if (it == j.end() || !it->is_array()) {
            out.error = "'data' field missing or not an array";
            return out;
        }
        out.positions.reserve(it->size());
        for (const auto& item : *it) {
            out.positions.push_back(parseOne(item));
        }
        out.ok = true;
        FOLIO_LOG_DEBUG("Parsed Upstox positions response");
    } catch (const std::exception& e) {
        out.error = std::string("JSON parse failure: ") + e.what();
        FOLIO_LOG_WARNING("Could not parse Upstox positions response");
    }
    return out;
}

PositionsResult UpstoxClient::getHoldings(long timeoutSeconds,
                                          int maxTransportAttempts) const {
    PositionsResult out;
    FOLIO_LOG_DEBUG("Fetching Upstox holdings");
    const std::string url = baseUrl_ + "/v2/portfolio/long-term-holdings";

    const std::map<std::string, std::string> headers = {
        {"Accept",        "application/json"},
        {"Api-Version",   "2.0"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };

    const HttpResponse resp = http_.get(url, headers, timeoutSeconds,
                                        maxTransportAttempts);
    out.httpStatus = resp.statusCode;
    out.rawBody    = resp.body;

    if (!resp.error.empty()) {
        out.error = "network error: " + resp.error;
        return out;
    }
    if (!resp.ok()) {
        out.error = "HTTP " + std::to_string(resp.statusCode) + " from Upstox holdings";
        return out;
    }

    try {
        const json j = json::parse(resp.body);
        if (j.value("status", "") != "success") {
            out.error = "Upstox holdings status != success";
            return out;
        }
        auto it = j.find("data");
        if (it == j.end() || !it->is_array()) {
            out.error = "'data' field missing or not an array";
            return out;
        }
        out.positions.reserve(it->size());
        for (const auto& item : *it) {
            Position holding = parseOne(item);
            if (std::fabs(holding.currentValue) <= 0.0 &&
                std::fabs(holding.lastPrice) > 0.0) {
                holding.currentValue = holding.lastPrice * holding.quantity * holding.multiplier;
            }
            holding.unrealised = holding.pnl;
            out.positions.push_back(std::move(holding));
        }
        out.ok = true;
        FOLIO_LOG_DEBUG("Parsed Upstox holdings response");
    } catch (const std::exception& e) {
        out.error = std::string("Holdings JSON parse failure: ") + e.what();
        FOLIO_LOG_WARNING("Could not parse Upstox holdings response");
    }
    return out;
}

NewsResult UpstoxClient::getNews(const std::string& category,
                                 long timeoutSeconds,
                                 int maxTransportAttempts) const {
    NewsResult out;
    FOLIO_LOG_DEBUG("Fetching Upstox news");
    // Validate category to prevent injection; support both 'holdings' and 'global' categories
    if (!security::validateNewsCategory(category)) {
        out.error = "invalid news category: " + category;
        return out;
    }
    
    const std::string url = baseUrl_ + "/v2/news?category=" + category;

    const std::map<std::string, std::string> headers = {
        {"Accept",        "application/json"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };

    const HttpResponse resp = http_.get(url, headers, timeoutSeconds,
                                        maxTransportAttempts);
    out.httpStatus = resp.statusCode;
    out.rawBody    = resp.body;

    if (!resp.error.empty()) {
        out.error = "network error: " + resp.error;
        return out;
    }
    if (!resp.ok()) {
        // Return descriptive HTTP errors for token renewal prompts
        if (resp.statusCode == 401 || resp.statusCode == 403) {
            out.error = "access token expired or unauthorized (HTTP " + std::to_string(resp.statusCode) + ")";
        } else {
            out.error = "HTTP " + std::to_string(resp.statusCode) + " from Upstox news API for category: " + category;
        }
        return out;
    }

    try {
        const json j = json::parse(resp.body);
        if (j.value("status", "") != "success") {
            const std::string apiError = j.value("error_code", "");
            out.error = !apiError.empty() ? "Upstox error: " + apiError : "Upstox news status != success";
            return out;
        }
        // Verify that the response contains a data field
        if (!j.contains("data")) {
            out.error = "Upstox news response missing 'data' field";
            return out;
        }
        out.ok = true;
    } catch (const std::exception& e) {
        out.error = std::string("News JSON parse failure: ") + e.what();
    }
    return out;
}

MarketHolidaysResult UpstoxClient::getMarketHolidays() const {
    MarketHolidaysResult out;
    FOLIO_LOG_DEBUG("Fetching Upstox market holidays");
    const std::map<std::string, std::string> headers = {
        {"Accept", "application/json"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };
    const HttpResponse response = http_.get(baseUrl_ + "/v2/market/holidays", headers);
    out.httpStatus = response.statusCode;
    out.rawBody = response.body;

    if (!response.error.empty()) {
        out.error = "network error: " + response.error;
        return out;
    }
    if (!response.ok()) {
        out.error = (response.statusCode == 401 || response.statusCode == 403)
            ? "access token expired or unauthorized (HTTP " + std::to_string(response.statusCode) + ")"
            : "HTTP " + std::to_string(response.statusCode) + " from Upstox market holidays API";
        return out;
    }
    if (!security::isValidMarketHolidaysResponse(response.body)) {
        out.error = "invalid Upstox market holidays response";
        return out;
    }
    out.ok = true;
    return out;
}

FundamentalsResult UpstoxClient::getFundamentals(const std::string& isin) const {
    FundamentalsResult out;
    FOLIO_LOG_DEBUG("Fetching Upstox fundamentals");
    if (isin.empty() || isin.size() > 32 ||
        isin.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789") != std::string::npos) {
        out.error = "invalid ISIN";
        return out;
    }
    const std::map<std::string, std::string> headers = {
        {"Accept", "application/json"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };
    const auto profile = http_.get(baseUrl_ + "/v2/fundamentals/" + isin + "/profile", headers);
    out.httpStatus = profile.statusCode;
    if (!profile.error.empty()) {
        out.error = "network error: " + profile.error;
        return out;
    }
    if (!profile.ok()) {
        out.error = "HTTP " + std::to_string(profile.statusCode) + " from Upstox fundamentals profile";
        return out;
    }
    const auto fetch = [&](const std::string& endpoint, std::string& output) {
        const auto response = http_.get(baseUrl_ + "/v2/fundamentals/" + isin + endpoint, headers);
        if (!response.error.empty()) {
            out.error = "network error: " + response.error;
            return false;
        }
        if (!response.ok()) {
            out.error = "HTTP " + std::to_string(response.statusCode) + " from Upstox fundamentals";
            return false;
        }
        try {
            const json payload = json::parse(response.body);
            if (payload.value("status", "") != "success") {
                out.error = "Upstox fundamentals response was not successful";
                return false;
            }
        } catch (const std::exception& error) {
            out.error = std::string("fundamentals JSON parse failure: ") + error.what();
            return false;
        }
        output = response.body;
        return true;
    };
    if (!fetch("/key-ratios", out.ratiosBody) ||
        !fetch("/balance-sheet?type=consolidated&fs=true", out.balanceSheetBody) ||
        !fetch("/income-statement?type=consolidated&time_period=yearly&fs=true", out.incomeStatementBody) ||
        !fetch("/cash-flow?type=consolidated&fs=true", out.cashFlowBody) ||
        !fetch("/corporate-actions", out.corporateActionsBody)) return out;
    try {
        const json profileJson = json::parse(profile.body);
        if (profileJson.value("status", "") != "success") {
            out.error = "Upstox fundamentals response was not successful";
            return out;
        }
        out.profileBody = profile.body;
        out.ok = true;
    } catch (const std::exception& error) {
        out.error = std::string("fundamentals JSON parse failure: ") + error.what();
    }
    return out;
}

namespace {

// Upstox requires the '|' inside instrument keys to be URL-encoded as %7C.
std::string urlEncodeKey(const std::string& k) {
    std::string out;
    out.reserve(k.size() + 4);
    for (char c : k) {
        if (c == '|') out += "%7C";
        else          out.push_back(c);
    }
    return out;
}

MarketQuoteResult fetchQuote(const HttpClient& http,
                             const std::string& url,
                             const std::map<std::string, std::string>& headers,
                             const std::string& label) {
    MarketQuoteResult out;
    const HttpResponse resp = http.get(url, headers);
    out.httpStatus = resp.statusCode;
    out.rawBody = resp.body;
    if (!resp.error.empty()) {
        out.error = "network error: " + resp.error;
        return out;
    }
    if (!resp.ok()) {
        out.error = "HTTP " + std::to_string(resp.statusCode) + " from Upstox " + label;
        return out;
    }
    try {
        const json payload = json::parse(resp.body);
        if (payload.value("status", "") != "success") {
            out.error = "Upstox " + label + " status != success";
            return out;
        }
        if (!payload.contains("data") || !payload["data"].is_object()) {
            out.error = "'data' missing or not an object in Upstox " + label + " response";
            return out;
        }
        out.ok = true;
    } catch (const std::exception& error) {
        out.error = label + " JSON parse failure: " + error.what();
    }
    return out;
}

} // namespace

LtpResult UpstoxClient::fetchLtp(const std::vector<std::string>& keys) const {
    LtpResult out;
    FOLIO_LOG_DEBUG("Fetching Upstox last-traded prices");
    if (keys.empty()) { out.ok = true; return out; }

    std::string joined;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (i > 0) joined += ',';
        joined += urlEncodeKey(keys[i]);
    }
    const std::string url =
        baseUrl_ + "/v2/market-quote/ltp?instrument_key=" + joined;

    const std::map<std::string, std::string> headers = {
        {"Accept",        "application/json"},
        {"Api-Version",   "2.0"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };

    const HttpResponse resp = http_.get(url, headers);
    out.httpStatus = resp.statusCode;
    out.rawBody    = resp.body;

    if (!resp.error.empty()) {
        out.error = "network error: " + resp.error;
        return out;
    }
    if (!resp.ok()) {
        out.error = "HTTP " + std::to_string(resp.statusCode) + " from Upstox LTP";
        return out;
    }
    try {
        const json j = json::parse(resp.body);
        if (j.value("status", "") != "success") {
            out.error = "Upstox LTP status != success";
            return out;
        }
        auto data = j.find("data");
        if (data == j.end() || !data->is_object()) {
            out.error = "'data' missing or not an object in LTP response";
            return out;
        }
        for (auto it = data->begin(); it != data->end(); ++it) {
            // The value carries both `instrument_token` (the canonical key)
            // and `last_price`. Prefer the token; fall back to the JSON key.
            const json& v = it.value();
            const std::string key = v.value("instrument_token", it.key());
            const double price = asDouble(v, "last_price", 0.0);
            if (!key.empty() && price > 0.0) out.ltp[key] = price;
        }
        out.ok = true;
    } catch (const std::exception& e) {
        out.error = std::string("LTP parse failure: ") + e.what();
    }
    return out;
}

MarketQuoteResult UpstoxClient::fetchMarketQuotes(const std::vector<std::string>& keys) const {
    FOLIO_LOG_DEBUG("Fetching Upstox market quotes");
    if (keys.empty()) return {true, 0, {}, R"({"status":"success","data":{}})"};
    std::string joined;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (i > 0) joined += ',';
        joined += urlEncodeKey(keys[i]);
    }
    const std::map<std::string, std::string> headers = {
        {"Accept", "application/json"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };
    return fetchQuote(http_, baseUrl_ + "/v2/market-quote/quotes?instrument_key=" + joined,
                      headers, "full market quotes");
}

WebSocketAuthorizationResult UpstoxClient::authorizeMarketDataFeed() const {
    WebSocketAuthorizationResult out;
    FOLIO_LOG_DEBUG("Requesting Upstox market-feed authorization");
    const std::map<std::string, std::string> headers = {
        {"Accept", "application/json"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };
    const HttpResponse resp = http_.get(
        baseUrl_ + "/v3/feed/market-data-feed/authorize", headers);
    out.httpStatus = resp.statusCode;
    out.rawBody = resp.body;
    if (!resp.error.empty()) {
        out.error = "network error: " + resp.error;
        return out;
    }
    if (!resp.ok()) {
        out.error = "HTTP " + std::to_string(resp.statusCode) + " from Upstox market feed authorization";
        return out;
    }
    try {
        const json payload = json::parse(resp.body);
        if (payload.value("status", "") != "success") {
            out.error = "Upstox market feed authorization status != success";
            return out;
        }
        out.authorizedRedirectUri = payload.value("data", json::object())
            .value("authorized_redirect_uri", "");
        if (out.authorizedRedirectUri.rfind("wss://", 0) != 0) {
            out.error = "Upstox authorization response did not contain a wss:// URL";
            return out;
        }
        out.ok = true;
    } catch (const std::exception& error) {
        out.error = std::string("market feed authorization JSON parse failure: ") + error.what();
    }
    return out;
}

MarketQuoteResult UpstoxClient::fetchOhlcQuotes(const std::vector<std::string>& keys,
                                                const std::string& interval) const {
    FOLIO_LOG_DEBUG("Fetching Upstox OHLC quotes");
    static const std::set<std::string> intervals = {"1d", "I1", "I30"};
    if (!intervals.count(interval)) {
        return {false, 0, "interval must be one of: 1d, I1, I30", {}};
    }
    if (keys.empty()) return {true, 0, {}, R"({"status":"success","data":{}})"};
    std::string joined;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (i > 0) joined += ',';
        joined += urlEncodeKey(keys[i]);
    }
    const std::map<std::string, std::string> headers = {
        {"Accept", "application/json"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };
    return fetchQuote(http_, baseUrl_ + "/v3/market-quote/ohlc?instrument_key=" + joined +
                          "&interval=" + interval, headers, "OHLC quotes");
}

HistoricalCandlesResult UpstoxClient::parseHistoricalCandlesResponse(
    const std::string& rawBody) {
    HistoricalCandlesResult result;
    try {
        const json payload = json::parse(rawBody);
        if (!payload.is_object() || payload.value("status", "") != "success") {
            result.error = "Upstox historical candle status was not successful";
            return result;
        }
        const auto data = payload.find("data");
        if (data == payload.end() || !data->is_object()) {
            result.error = "Upstox historical candle response did not contain data";
            return result;
        }
        const auto candles = data->find("candles");
        if (candles == data->end() || !candles->is_array()) {
            result.error = "Upstox historical candle response did not contain candles";
            return result;
        }

        result.candles.reserve(candles->size());
        for (const auto& item : *candles) {
            if (!item.is_array() || item.size() < 5 || !item[0].is_string()) {
                result.error = "Upstox returned a malformed historical candle";
                result.candles.clear();
                return result;
            }
            HistoricalCandle candle;
            candle.timestamp = item[0].get<std::string>();
            const auto open = candleValue(item[1]);
            const auto high = candleValue(item[2]);
            const auto low = candleValue(item[3]);
            const auto close = candleValue(item[4]);
            if (candle.timestamp.size() < 10 || !open || !high || !low || !close ||
                *open <= 0.0 || *high <= 0.0 || *low <= 0.0 || *close <= 0.0 ||
                *high < *low || *open < *low || *open > *high ||
                *close < *low || *close > *high) {
                result.error = "Upstox returned invalid historical candle values";
                result.candles.clear();
                return result;
            }
            candle.open = *open;
            candle.high = *high;
            candle.low = *low;
            candle.close = *close;
            result.candles.push_back(std::move(candle));
        }

        std::stable_sort(result.candles.begin(), result.candles.end(),
                         [](const HistoricalCandle& left,
                            const HistoricalCandle& right) {
                             return left.timestamp < right.timestamp;
                         });
        for (std::size_t index = 1; index < result.candles.size(); ++index) {
            if (result.candles[index - 1].timestamp ==
                result.candles[index].timestamp) {
                result.error = "Upstox returned duplicate historical candle timestamps";
                result.candles.clear();
                return result;
            }
        }
        result.ok = true;
    } catch (const std::exception&) {
        result.error = "Could not parse Upstox historical candle response";
        result.candles.clear();
    }
    return result;
}

HistoricalCandlesResult UpstoxClient::fetchHistoricalDailyCandles(
    const std::string& instrumentKey, unsigned lookbackDays) const {
    HistoricalCandlesResult result;
    if (instrumentKey.size() > 64 || !security::validateSymbol(instrumentKey)) {
        result.error = "invalid instrument key";
        return result;
    }
    if (lookbackDays == 0 || lookbackDays > 365) {
        result.error = "lookbackDays must be between 1 and 365";
        return result;
    }

    const auto now = std::chrono::system_clock::now();
    const std::string toDate = istDate(now);
    const std::string fromDate = istDate(
        now - std::chrono::hours(24 * lookbackDays));
    if (toDate.empty() || fromDate.empty()) {
        result.error = "could not determine the India-market date range";
        return result;
    }

    const std::string url = baseUrl_ + "/v3/historical-candle/" +
        urlEncodeKey(instrumentKey) + "/days/1/" + toDate + "/" + fromDate;
    const std::map<std::string, std::string> headers = {
        {"Accept", "application/json"},
        {"Authorization", "Bearer " + currentAccessToken()},
    };
    const HttpResponse response = http_.get(url, headers, 20, 1);
    result.httpStatus = response.statusCode;
    if (!response.error.empty()) {
        result.error = "network error: " + response.error;
        return result;
    }
    if (!response.ok()) {
        result.error = "HTTP " + std::to_string(response.statusCode) +
                       " from Upstox historical candles";
        return result;
    }

    result = parseHistoricalCandlesResponse(response.body);
    result.httpStatus = response.statusCode;
    return result;
}

} // namespace folio
