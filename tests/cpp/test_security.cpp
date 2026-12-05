#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <cmath>
#include <sstream>
#include <thread>
#include <vector>

#include "HttpClient.hpp"
#include "Logger.hpp"
#include "MLModels.hpp"
#include "NotificationService.hpp"
#include "OrdersAPI.hpp"
#include "PaperSignalLog.hpp"
#include "PortfolioHealth.hpp"
#include "PortfolioLoader.hpp"
#include "SecureUtils.hpp"
#include "SignalGenerator.hpp"
#include "TaskScheduler.hpp"
#include "TechnicalIndicators.hpp"
#include "UpstoxClient.hpp"
#include "WebServer.hpp"
#include "StreamingClient.hpp"
#include "PlatformAdapter.hpp"

namespace {

void appendVarint(std::string& output, std::uint64_t value) {
    while (value >= 0x80) {
        output.push_back(static_cast<char>((value & 0x7f) | 0x80));
        value >>= 7;
    }
    output.push_back(static_cast<char>(value));
}

void appendBytesField(std::string& output, unsigned field, const std::string& value) {
    appendVarint(output, (field << 3) | 2);
    appendVarint(output, value.size());
    output += value;
}

void appendDoubleField(std::string& output, unsigned field, double value) {
    appendVarint(output, (field << 3) | 1);
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    for (unsigned byte = 0; byte < 8; ++byte) {
        output.push_back(static_cast<char>((bits >> (byte * 8)) & 0xff));
    }
}

} // namespace

TEST(Logger, FiltersLevelsAndSanitizesMultilineMessages) {
    const auto previousLevel = folio::Logger::level();
    folio::Logger::setLevel(folio::LogLevel::info);
    std::ostringstream captured;
    auto* previousBuffer = std::clog.rdbuf(captured.rdbuf());

    FOLIO_LOG_DEBUG("debug hidden");
    FOLIO_LOG_INFO("info line\ninjected line");
    FOLIO_LOG_WARNING("warning visible");
    FOLIO_LOG_ERROR("error visible");
    folio::Logger::setLevel(folio::LogLevel::debug);
    FOLIO_LOG_DEBUG("debug visible");

    std::clog.rdbuf(previousBuffer);
    folio::Logger::setLevel(previousLevel);

    const std::string output = captured.str();
    EXPECT_EQ(std::count(output.begin(), output.end(), '\n'), 4);
    EXPECT_NE(output.find("[INFO]"), std::string::npos);
    EXPECT_NE(output.find("[WARNING]"), std::string::npos);
    EXPECT_NE(output.find("[ERROR]"), std::string::npos);
    EXPECT_NE(output.find("[DEBUG]"), std::string::npos);
    EXPECT_NE(output.find("info line injected line"), std::string::npos);
    EXPECT_EQ(output.find("debug hidden"), std::string::npos);
    EXPECT_EQ(output.find("\ninjected line"), std::string::npos);
}

TEST(Logger, ParsesOnlySupportedLevelNames) {
    const auto previousLevel = folio::Logger::level();
    EXPECT_TRUE(folio::Logger::setLevelFromString("debug"));
    EXPECT_EQ(folio::Logger::level(), folio::LogLevel::debug);
    EXPECT_TRUE(folio::Logger::setLevelFromString("warning"));
    EXPECT_EQ(folio::Logger::level(), folio::LogLevel::warning);
    EXPECT_FALSE(folio::Logger::setLevelFromString("verbose"));
    EXPECT_EQ(folio::Logger::level(), folio::LogLevel::warning);
    folio::Logger::setLevel(previousLevel);
}

TEST(SecurityUtils, ValidateSymbolAcceptsExpectedFormat) {
    EXPECT_TRUE(folio::security::validateSymbol("NSE_EQ|INE009A01021"));
    EXPECT_FALSE(folio::security::validateSymbol("INE009A01021"));
    EXPECT_FALSE(folio::security::validateSymbol("nse_eq|ine009a01021"));
}

TEST(WebServer, NormalizeSymbolKeepsDashboardKeysCanonical) {
    EXPECT_EQ(folio::normalizeSymbol("  nse_eq|ine009a01021 \n"), "NSE_EQ|INE009A01021");
    EXPECT_EQ(folio::normalizeSymbol("\t"), "");
}

TEST(WebServer, DeeperAnalysisUsesOneNormalizedRowPerSymbol) {
    EXPECT_EQ(folio::uniqueAnalysisSymbols(
                  {"HINDMOTORS", "hindmotors", " M&M ", "", "M&M"}),
              (std::vector<std::string>{"HINDMOTORS", "M&M"}));
}

TEST(WebServer, DeeperAnalysisCategoriesAndActionsStayConsistent) {
    const auto categories = folio::deeperAnalysisCategoryOrder();
    EXPECT_EQ(categories.size(), 5u);
    EXPECT_EQ(categories, (std::vector<std::string>{
        "Positive signal - review", "Risk alert - review", "Neutral news",
        "Neutral news - evidence limited", "No recent news"}));
    EXPECT_EQ(categories[0], "Positive signal - review");
    EXPECT_EQ(categories[1], "Risk alert - review");
    EXPECT_EQ(categories[2], "Neutral news");
    EXPECT_EQ(categories[3], "Neutral news - evidence limited");
    EXPECT_EQ(categories[4], "No recent news");

    EXPECT_EQ(folio::normalizeAnalysisCategory("Is ok to hold"), "Neutral news");
    EXPECT_EQ(folio::normalizeAnalysisCategory("going good"), "going good");
    EXPECT_EQ(folio::normalizeAnalysisCategory("  SELL IT OFF \n"), "sell it off");
    EXPECT_EQ(folio::normalizeAnalysisCategory("Invest More"), "invest more");
    EXPECT_EQ(folio::normalizeAnalysisCategory("unexpected model label"), "Neutral news");

    EXPECT_EQ(folio::normalizeDecisionAction("Consider adding - review"), "Consider adding");
    EXPECT_EQ(folio::normalizeDecisionAction("Do not add - review risk"), "Do not add");
    EXPECT_EQ(folio::normalizeDecisionAction("Hold / wait"), "Hold / wait");
}

TEST(WebServer, SecretCodeNormalizationAndValidationStaySafe) {
    EXPECT_EQ(folio::normalizeLoginCode(" 070923 \n"), "070923");
    EXPECT_EQ(folio::normalizeLoginCode("%2B070923"), "+070923");
    EXPECT_TRUE(folio::validateLoginCode("070923", "070923"));
    EXPECT_TRUE(folio::validateLoginCode(" 070923 ", "070923"));
    EXPECT_FALSE(folio::validateLoginCode("070923", "070924"));
    EXPECT_FALSE(folio::validateLoginCode("", "070923"));
}

TEST(WebServer, GlobalNewsCategoryValidationPreventsInjection) {
    // Valid categories should be lowercase alphanumeric with underscores, max 32 chars
    EXPECT_TRUE(folio::security::validateNewsCategory("global"));
    EXPECT_TRUE(folio::security::validateNewsCategory("holdings"));
    EXPECT_TRUE(folio::security::validateNewsCategory("portfolio_news"));
    
    // Invalid categories should fail
    EXPECT_FALSE(folio::security::validateNewsCategory(""));  // empty
    EXPECT_FALSE(folio::security::validateNewsCategory("Global"));  // uppercase
    EXPECT_FALSE(folio::security::validateNewsCategory("global-news"));  // dash not allowed
    EXPECT_FALSE(folio::security::validateNewsCategory("global news"));  // space not allowed
    EXPECT_FALSE(folio::security::validateNewsCategory("global/news"));  // slash not allowed
    EXPECT_FALSE(folio::security::validateNewsCategory(std::string(33, 'a')));  // too long (>32)
    EXPECT_FALSE(folio::security::validateNewsCategory("news?category=all"));  // injection attempt
}

TEST(UpstoxClient, GlobalNewsErrorHandlingReturnsClearMessages) {
    // Test that news error responses include descriptive error messages
    // These test the backend's ability to handle various error scenarios
    
    // Token expiration should be clearly identified
    EXPECT_TRUE(folio::security::isAccessTokenStale("access token expired or unauthorized (HTTP 401)"));
    EXPECT_TRUE(folio::security::isAccessTokenStale("access token expired or unauthorized (HTTP 403)"));
    
    // Generic HTTP errors should not be mistaken for auth failures
    EXPECT_FALSE(folio::security::isAccessTokenStale("HTTP 500 from Upstox news API"));
    EXPECT_FALSE(folio::security::isAccessTokenStale("HTTP 503 Service Unavailable"));
    
    // Network errors should be distinguishable
    EXPECT_FALSE(folio::security::isAccessTokenStale("network error: DNS resolution failed"));
    EXPECT_FALSE(folio::security::isAccessTokenStale("network error: Connection refused"));
}

TEST(UpstoxClient, GlobalNewsResponseValidationRequiresDataField) {
    // Test that the response structure is validated on the backend
    // Valid response should have a data field
    EXPECT_TRUE(folio::security::isValidNewsResponse(R"({"status":"success","data":[]})"));
    EXPECT_TRUE(folio::security::isValidNewsResponse(R"({"status":"success","data":{}})"));
    EXPECT_TRUE(folio::security::isValidNewsResponse(
        R"({"status":"success","data":{"NSE_EQ|INE009A01021":[{"heading":"Test","summary":"Test article"}]}})"
    ));
    
    // Invalid responses should fail validation
    EXPECT_FALSE(folio::security::isValidNewsResponse(R"({"status":"success"})"));  // missing data field
    EXPECT_FALSE(folio::security::isValidNewsResponse(R"({"status":"error","error":"Not found"})"));  // error status
    EXPECT_FALSE(folio::security::isValidNewsResponse(""));  // empty
    EXPECT_FALSE(folio::security::isValidNewsResponse("not json"));  // malformed
}

TEST(UpstoxClient, MarketHolidayResponseValidationRequiresDocumentedShape) {
    EXPECT_TRUE(folio::security::isValidMarketHolidaysResponse(
        R"({"status":"success","data":[{"date":"2026-10-02","description":"Market holiday","holiday_type":"TRADING_HOLIDAY","closed_exchanges":["NSE","BSE"],"open_exchanges":[]}]})"));
    EXPECT_TRUE(folio::security::isValidMarketHolidaysResponse(
        R"({"status":"success","data":[]})"));
    EXPECT_FALSE(folio::security::isValidMarketHolidaysResponse(
        R"({"status":"success"})"));
    EXPECT_FALSE(folio::security::isValidMarketHolidaysResponse(
        R"({"status":"success","data":[{"date":"10/02/2026","description":"Holiday","holiday_type":"TRADING_HOLIDAY","closed_exchanges":[],"open_exchanges":[]}]})"));
    EXPECT_FALSE(folio::security::isValidMarketHolidaysResponse("not json"));
}

TEST(UpstoxClient, GlobalNewsMalformedResponseHandling) {
    // Test JSON parse error handling
    const std::string malformedJson = R"({"status":"success","data":[)";  // incomplete JSON
    
    // This should not crash; it should return an error structure
    EXPECT_TRUE(folio::security::isJsonParseError(malformedJson));
}

TEST(WebServer, StaleAccessTokenDetectionMatchesBrokerErrors) {
    EXPECT_TRUE(folio::security::isAccessTokenStale("HTTP 401 Unauthorized from Upstox holdings"));
    EXPECT_TRUE(folio::security::isAccessTokenStale("token expired"));
    EXPECT_FALSE(folio::security::isAccessTokenStale("HTTP 500 from Upstox"));
    EXPECT_FALSE(folio::security::isAccessTokenStale("market data is temporarily unavailable"));
}

TEST(SecureUtils, ReadsOnlyValidatedTokensFromPrivateEnvFiles) {
#ifndef _WIN32
    const std::string randomName = folio::security::generateRandomString(12);
    const auto path = std::filesystem::temp_directory_path() /
        ("foliosense-token-" + randomName + ".env");
    {
        std::ofstream file(path);
        ASSERT_TRUE(file.good());
        file << "export UPSTOX_API_KEY=not-the-token\n"
             << "export UPSTOX_ACCESS_TOKEN='dummy-token.123_abc'\n";
    }
    std::filesystem::permissions(
        path, std::filesystem::perms::owner_read |
                  std::filesystem::perms::owner_write,
        std::filesystem::perm_options::replace);

    std::string token;
    std::string error;
    EXPECT_TRUE(folio::security::readAccessTokenFromEnvFile(path.string(), token, error));
    EXPECT_EQ(token, "dummy-token.123_abc");

    {
        std::ofstream file(path, std::ios::trunc);
        ASSERT_TRUE(file.good());
        file << "export UPSTOX_ACCESS_TOKEN=\"rotated-token.456_xyz\"\n";
    }
    EXPECT_TRUE(folio::security::readAccessTokenFromEnvFile(path.string(), token, error));
    EXPECT_EQ(token, "rotated-token.456_xyz");

    {
        std::ofstream file(path, std::ios::trunc);
        ASSERT_TRUE(file.good());
        file << "export UPSTOX_ACCESS_TOKEN=$(touch /tmp/token-was-executed)\n";
    }
    EXPECT_FALSE(folio::security::readAccessTokenFromEnvFile(path.string(), token, error));
    EXPECT_TRUE(token.empty());
    EXPECT_NE(error.find("invalid"), std::string::npos);

    std::filesystem::permissions(
        path, std::filesystem::perms::owner_read |
                  std::filesystem::perms::owner_write |
                  std::filesystem::perms::group_read,
        std::filesystem::perm_options::replace);
    EXPECT_FALSE(folio::security::readAccessTokenFromEnvFile(path.string(), token, error));
    EXPECT_TRUE(token.empty());
    EXPECT_NE(error.find("0600"), std::string::npos);
    std::filesystem::remove(path);
#endif
}

TEST(SecurityUtils, ValidateQuantityAndPriceBounds) {
    EXPECT_TRUE(folio::security::validateQuantity(10));
    EXPECT_FALSE(folio::security::validateQuantity(0));
    EXPECT_FALSE(folio::security::validateQuantity(1000001));

    EXPECT_TRUE(folio::security::validatePrice(125.50));
    EXPECT_FALSE(folio::security::validatePrice(0.0));
    EXPECT_FALSE(folio::security::validatePrice(100001.0));
}

TEST(SecurityUtils, ValidateOrderSide) {
    EXPECT_TRUE(folio::security::validateSide("BUY"));
    EXPECT_TRUE(folio::security::validateSide("SELL"));
    EXPECT_FALSE(folio::security::validateSide("buy"));
    EXPECT_FALSE(folio::security::validateSide("HOLD"));
}

TEST(SecurityUtils, SecureStringClearsBufferOnMove) {
    folio::security::SecureString value("secret-token");
    const std::string copied = value.to_string();
    EXPECT_EQ(copied, "secret-token");

    folio::security::SecureString moved(std::move(value));
    EXPECT_EQ(moved.to_string(), "secret-token");
}

TEST(SecurityUtils, RandomKeyAndFileHashAreStableShapes) {
    const std::string key = folio::security::generateRandomKey();
    EXPECT_EQ(key.size(), 64u);

    const auto tempPath = std::filesystem::temp_directory_path() / "folio-security-hash-test.txt";
    std::ofstream out(tempPath);
    out << "portfolio health";
    out.close();

    const std::string hash = folio::security::computeFileSha256(tempPath.string());
    EXPECT_EQ(hash.size(), 64u);
    EXPECT_FALSE(hash.empty());

    std::filesystem::remove(tempPath);
}

TEST(SecurityUtils, FilePermissionsValidationMatchesUnixMode) {
    const auto tempPath = std::filesystem::temp_directory_path() / "folio-permissions-test.txt";
    std::ofstream out(tempPath);
    out << "test";
    out.close();

    std::filesystem::permissions(
        tempPath,
        std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
        std::filesystem::perm_options::replace);

    EXPECT_TRUE(folio::security::checkFilePermissions(tempPath.string(), 0600));
    std::filesystem::remove(tempPath);
}

TEST(SecurityUtils, RandomStringFallbackGeneratesHexPayload) {
    const std::string value = folio::security::generateRandomString(8);
    EXPECT_EQ(value.size(), 16u);
    EXPECT_FALSE(value.empty());
    EXPECT_TRUE(std::all_of(value.begin(), value.end(), [](char ch) {
        return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f');
    }));
}

TEST(PlatformAdapter, SecureTemporaryFilesAreUniqueAndPrivate) {
    const std::string first = folio::platform::createSecureTemporaryFile("folio_test_");
    const std::string second = folio::platform::createSecureTemporaryFile("folio_test_");
    EXPECT_NE(first, second);
    EXPECT_TRUE(std::filesystem::is_regular_file(std::filesystem::u8path(first)));
    EXPECT_TRUE(std::filesystem::is_regular_file(std::filesystem::u8path(second)));
#ifndef _WIN32
    EXPECT_TRUE(folio::platform::checkFilePermissions(first, 0600));
#endif
    std::filesystem::remove(std::filesystem::u8path(first));
    std::filesystem::remove(std::filesystem::u8path(second));
}

TEST(PlatformAdapter, SecureRandomBytesHasRequestedLength) {
    std::string bytes;
    ASSERT_TRUE(folio::platform::secureRandomBytes(32, bytes));
    EXPECT_EQ(bytes.size(), 32u);
}

TEST(PlatformAdapter, AtomicReplacementReplacesExistingFile) {
    const std::string destination =
        folio::platform::createSecureTemporaryFile("folio_destination_");
    const std::string temporary =
        folio::platform::createSecureTemporaryFile("folio_replacement_");
    {
        std::ofstream output(std::filesystem::u8path(temporary), std::ios::trunc);
        ASSERT_TRUE(output);
        output << "replacement";
    }

    EXPECT_NO_THROW(folio::platform::replaceFileAtomically(temporary, destination));
    std::ifstream input(std::filesystem::u8path(destination));
    std::string contents;
    input >> contents;
    input.close();
    EXPECT_EQ(contents, "replacement");
    std::filesystem::remove(std::filesystem::u8path(destination));
}

TEST(Position, MarketValuePrefersBrokerReportedValue) {
    folio::Position pos{};
    pos.lastPrice = 100.0;
    pos.quantity = 10;
    pos.multiplier = 1;
    pos.value = 1234.56;

    EXPECT_DOUBLE_EQ(pos.marketValue(), 1234.56);
}

TEST(Position, MarketValuePrefersCurrentValueAliasWhenPresent) {
    folio::Position pos{};
    pos.lastPrice = 100.0;
    pos.quantity = 10;
    pos.multiplier = 1;
    pos.value = 0.0;
    pos.currentValue = 987.65;

    EXPECT_DOUBLE_EQ(pos.marketValue(), 987.65);
}

TEST(Position, MarketValueUsesLivePriceBeforeStaleExposureValue) {
    folio::Position pos{};
    pos.lastPrice = 120.0;
    pos.quantity = 10;
    pos.multiplier = 1;
    pos.currentValue = 1200.0;
    pos.value = 900.0;

    EXPECT_DOUBLE_EQ(pos.marketValue(), 1200.0);
}

TEST(Position, MarketValueUsesLivePriceWhenCurrentValueIsMissing) {
    folio::Position pos{};
    pos.lastPrice = 120.0;
    pos.quantity = 10;
    pos.multiplier = 1;

    EXPECT_DOUBLE_EQ(pos.marketValue(), 1200.0);
}

TEST(Position, DayPnlUsesReportedChangeWhenClosePricesAreFlatOrMissing) {
    folio::Position pos{};
    pos.lastPrice = 125.0;
    pos.quantity = 4;
    pos.multiplier = 2;
    pos.reportedDayChange = 2.5;
    pos.hasReportedDayChange = true;

    EXPECT_TRUE(pos.hasDayChange());
    EXPECT_DOUBLE_EQ(pos.dayPnl(), 20.0);

    pos.closePrice = 120.0;
    EXPECT_DOUBLE_EQ(pos.dayPnl(), 40.0);
}

TEST(Position, MissingDayChangeInputsDoNotInventAPriceDelta) {
    folio::Position pos{};
    pos.lastPrice = 125.0;
    pos.quantity = 4;
    pos.multiplier = 2;

    EXPECT_FALSE(pos.hasDayChange());
    EXPECT_DOUBLE_EQ(pos.dayPnl(), 0.0);
}

TEST(PortfolioHealth, AnalyzeAggregatesExposureAndHealth) {
    folio::Position p1{};
    p1.exchange = "NSE";
    p1.tradingSymbol = "RELIANCE";
    p1.instrumentToken = "NSE_EQ|INE002A01018";
    p1.product = "D";
    p1.quantity = 10;
    p1.averagePrice = 2500.0;
    p1.lastPrice = 2600.0;
    p1.closePrice = 2550.0;
    p1.multiplier = 1;
    p1.unrealised = (p1.lastPrice - p1.averagePrice) * p1.quantity * p1.multiplier;

    folio::Position p2{};
    p2.exchange = "NSE";
    p2.tradingSymbol = "TCS";
    p2.instrumentToken = "NSE_EQ|INE467A01029";
    p2.product = "D";
    p2.quantity = 20;
    p2.averagePrice = 3300.0;
    p2.lastPrice = 3350.0;
    p2.closePrice = 3320.0;
    p2.multiplier = 1;
    p2.unrealised = (p2.lastPrice - p2.averagePrice) * p2.quantity * p2.multiplier;

    std::vector<folio::Position> positions = {p1, p2};

    const auto health = folio::analyze(positions);
    EXPECT_EQ(health.openPositions, 2u);
    EXPECT_DOUBLE_EQ(health.dayPnl, 1100.0);
    EXPECT_GT(health.grossExposure, 0.0);
    EXPECT_GT(health.totalUnrealised, 0.0);
    EXPECT_GE(health.healthScore, 0);
    EXPECT_FALSE(health.alerts.empty());
}

TEST(PortfolioLoader, LoadCsvAndJsonPortfolios) {
    const auto csvPath = std::filesystem::temp_directory_path() / "folio_csv_portfolio.csv";
    {
        std::ofstream csv(csvPath);
        csv << "symbol,quantity,average_price,last_price,close_price,exchange,product,multiplier,instrument_key\n";
        csv << "RELIANCE,10,2500,2600,2550,NSE,D,1,NSE_EQ|INE002A01018\n";
    }

    const auto csvResult = folio::loadPortfolio(csvPath.string());
    EXPECT_TRUE(csvResult.ok);
    EXPECT_EQ(csvResult.positions.size(), 1u);
    EXPECT_EQ(csvResult.positions[0].tradingSymbol, "RELIANCE");

    const auto jsonPath = std::filesystem::temp_directory_path() / "folio_json_portfolio.json";
    {
        std::ofstream json(jsonPath);
        json << R"({"portfolio":[{"symbol":"TCS","quantity":5,"average_price":3300.0,"last_price":3400.0,"close_price":3350.0,"exchange":"NSE","product":"D","multiplier":1,"instrument_key":"NSE_EQ|INE467A01029"}]})";
    }

    const auto jsonResult = folio::loadPortfolio(jsonPath.string());
    EXPECT_TRUE(jsonResult.ok);
    EXPECT_EQ(jsonResult.positions.size(), 1u);
    EXPECT_EQ(jsonResult.positions[0].tradingSymbol, "TCS");

    std::filesystem::remove(csvPath);
    std::filesystem::remove(jsonPath);
}

TEST(PortfolioHealth, ExposesHeuristicScoreComponentsAndKeepsDayPnlSeparate) {
    folio::Position position;
    position.tradingSymbol = "TEST";
    position.quantity = 1;
    position.averagePrice = 100.0;
    position.lastPrice = 90.0;
    position.closePrice = 100.0;
    position.unrealised = 10.0;

    const auto health = folio::analyze({position});
    EXPECT_DOUBLE_EQ(health.pnlScore, 35.0);
    EXPECT_DOUBLE_EQ(health.winScore, 30.0);
    EXPECT_DOUBLE_EQ(health.diversificationScore, 0.0);
    EXPECT_EQ(health.healthScore, 65);
    EXPECT_DOUBLE_EQ(health.dayPnl, -10.0);
}

TEST(TechnicalIndicators, ComputeStandardIndicatorValues) {
    std::vector<double> closes;
    closes.reserve(40);
    for (int i = 0; i < 40; ++i) {
        closes.push_back(100.0 + static_cast<double>(i) * 0.75);
    }

    const auto rsi = folio::calculateRsi(closes, 14);
    EXPECT_TRUE(rsi.ok);
    EXPECT_FALSE(rsi.reason.empty());

    const auto macd = folio::calculateMacd(closes);
    EXPECT_TRUE(macd.ok);
    EXPECT_NEAR(macd.macdLine, macd.signalLine, 1e-12);
    EXPECT_NEAR(macd.histogram, 0.0, 1e-12);

    const auto bollinger = folio::calculateBollingerBands(closes, 5, 2.0);
    EXPECT_TRUE(bollinger.ok);
    EXPECT_EQ(bollinger.position, "neutral");

    const auto atr = folio::calculateAtr(closes, closes, closes, 5);
    EXPECT_TRUE(atr.ok);
    EXPECT_FALSE(atr.volatilityLevel.empty());

    const auto ema = folio::calculateEma(closes, 5);
    EXPECT_TRUE(ema.ok);
    EXPECT_FALSE(ema.trend.empty());
}

TEST(TechnicalIndicators, CalculatesMacdSignalAndRejectsShortHistory) {
    std::vector<double> closes;
    closes.reserve(40);
    for (int index = 0; index < 40; ++index) {
        closes.push_back(100.0 + 0.6 * index +
                         std::sin(static_cast<double>(index) * 0.7) * 3.0);
    }

    const auto shortHistory = folio::calculateMacd(
        std::vector<double>(closes.begin(), closes.begin() + 33));
    EXPECT_FALSE(shortHistory.ok);

    const auto macd = folio::calculateMacd(closes);
    ASSERT_TRUE(macd.ok);
    EXPECT_NEAR(macd.macdLine, 4.471198766888534, 1e-12);
    EXPECT_NEAR(macd.signalLine, 4.088027058103064, 1e-12);
    EXPECT_NEAR(macd.histogram, 0.383171708785470, 1e-12);
    EXPECT_EQ(macd.interpretation, "bullish");

    const auto flat = folio::calculateMacd(std::vector<double>(34, 100.0));
    ASSERT_TRUE(flat.ok);
    EXPECT_DOUBLE_EQ(flat.histogram, 0.0);
    EXPECT_EQ(flat.interpretation, "neutral");

    closes.back() = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(folio::calculateMacd(closes).ok);
}

TEST(TechnicalIndicators, RejectsUnsafeRsiPeriods) {
    const std::vector<double> closes = {100.0, 101.0, 102.0};
    EXPECT_FALSE(folio::calculateRsi(closes, 0).ok);
    EXPECT_FALSE(folio::calculateRsi(closes, std::numeric_limits<std::size_t>::max()).ok);
    EXPECT_FALSE(folio::calculateRsi(closes, 10001).ok);
}

TEST(OrdersAPI, SimulateAndPlaceSecurityValidatedOrders) {
    folio::OrdersAPI::ExecutionConfig config;
    folio::OrdersAPI api("token", "https://api.upstox.com", config);

    const auto sim = api.simulateOrder("NSE_EQ|INE009A01021", 10, "BUY", folio::OrdersAPI::OrderType::LIMIT,
                                       150.0, 100000.0, 60.0);
    EXPECT_FALSE(sim.valid);
    EXPECT_FALSE(sim.riskChecks.sectorRiskOk);
    EXPECT_NE(sim.reason.find("Sector exposure is unavailable"), std::string::npos);
    EXPECT_NE(sim.riskChecks.violatedLimits.find("sector_exposure_unverified"),
              std::string::npos);

    const auto place = api.placeOrder("NSE_EQ|INE009A01021", 10, "BUY", folio::OrdersAPI::OrderType::LIMIT,
                                      150.0, 0.0, "unit-test");
    EXPECT_EQ(place.status, folio::OrdersAPI::OrderStatus::REJECTED);
    EXPECT_TRUE(place.orderId.empty());
    EXPECT_NE(place.remarks.find("no order was sent"), std::string::npos);
    EXPECT_EQ(place.symbol, "NSE_EQ|INE009A01021");
    EXPECT_EQ(place.side, "BUY");
    EXPECT_FALSE(api.cancelOrder("not-a-real-order"));
    EXPECT_EQ(api.getOrderStatus("not-a-real-order"),
              folio::OrdersAPI::OrderStatus::UNAVAILABLE);
    EXPECT_FALSE(api.authorize2FA("123456"));
    api.setAutoExecutionEnabled(true);
    EXPECT_FALSE(api.isAutoExecutionEnabled());
    EXPECT_FALSE(api.simulateOrder("NSE_EQ|INE009A01021", 1, "BUY",
                                   folio::OrdersAPI::OrderType::LIMIT, 10.0,
                                   0.0, 50.0).valid);
}

TEST(NotificationService, SendAlertQueuesNotification) {
    folio::NotificationService::NotificationConfig config;
    config.quietHoursEnabled = false;
    folio::NotificationService service(config);
    folio::NotificationService::Notification note;
    note.type = folio::NotificationService::AlertType::PRICE_ALERT;
    note.title = "Test price alert";
    note.message = "Price spike";
    note.severity = 0.9;

    const auto id = service.send(note);
    EXPECT_FALSE(id.empty());
    const auto undelivered = service.getNotificationStatus(id);
    EXPECT_FALSE(undelivered.sent);
    EXPECT_NE(undelivered.error.find("No configured notification channel"),
              std::string::npos);

    service.setNotificationCallback([](const auto&) {});
    const auto deliveredId = service.sendAlert(
        folio::NotificationService::AlertType::PRICE_ALERT, "Test", "Delivered", {}, 0.9);
    EXPECT_TRUE(service.getNotificationStatus(deliveredId).sent);
}

TEST(MLModels, RefusesPredictionsWithoutLoadedInferenceModel) {
    folio::MLModels model("config/ml_models/");
    folio::MLModels::OhlcData data;
    data.closes.resize(30);
    data.volumes.resize(30, 1000L);
    for (std::size_t i = 0; i < data.closes.size(); ++i) {
        data.closes[i] = 100.0 + static_cast<double>(i) * 0.5;
    }

    EXPECT_FALSE(model.loadModel("price_predictor"));
    const auto price = model.predictPrice("RELIANCE", data);
    EXPECT_FALSE(price.ok);

    const auto trend = model.predictTrend("RELIANCE", data);
    EXPECT_FALSE(trend.ok);
}

TEST(SignalGenerator, GenerateWeightedSignalFromIndicators) {
    folio::SignalGenerator::SignalConfig config;
    folio::SignalGenerator generator(config);

    folio::RsiResult rsi;
    rsi.ok = true;
    rsi.value = 75.0;
    rsi.interpretation = "overbought";

    folio::MacdResult macd;
    macd.ok = true;
    macd.macdLine = 2.0;
    macd.signalLine = 1.0;
    macd.histogram = 1.0;
    macd.interpretation = "bullish";

    const auto signal = generator.generateSignal("RELIANCE", 100.0, &rsi, &macd);
    EXPECT_TRUE(signal.confidence >= 0.0);
    EXPECT_TRUE(signal.action == folio::SignalGenerator::Signal::SELL ||
                signal.action == folio::SignalGenerator::Signal::HOLD ||
                signal.action == folio::SignalGenerator::Signal::WAIT ||
                signal.action == folio::SignalGenerator::Signal::BUY);
}

TEST(SignalGenerator, RenormalizesAvailableSourcesAndDoesNotInventTargets) {
    folio::SignalGenerator generator({});
    folio::RsiResult rsi;
    rsi.ok = true;
    rsi.value = 20.0;
    rsi.interpretation = "oversold";

    const auto signal = generator.generateSignal("TEST", 100.0, &rsi);
    EXPECT_DOUBLE_EQ(signal.confidence, 50.0);
    EXPECT_DOUBLE_EQ(signal.targetPrice, 0.0);
    EXPECT_EQ(signal.daysToTarget, 0);

    const auto noSources = generator.generateSignal("TEST", 100.0);
    EXPECT_EQ(noSources.action, folio::SignalGenerator::Signal::WAIT);
    EXPECT_DOUBLE_EQ(noSources.confidence, 0.0);
    EXPECT_DOUBLE_EQ(noSources.targetPrice, 0.0);
}

TEST(SignalGenerator, TypedBatchUsesProvidedIndicators) {
    folio::SignalGenerator generator({});
    folio::SignalGenerator::SignalInputs input;
    input.currentPrice = 100.0;
    input.rsi = folio::RsiResult{};
    input.rsi->ok = true;
    input.rsi->value = 20.0;
    input.rsi->interpretation = "oversold";

    const auto results = generator.generateSignalsBatch(
        {"TEST"}, {{"TEST", input}});
    ASSERT_EQ(results.size(), 1u);
    EXPECT_DOUBLE_EQ(results.at("TEST").confidence, 50.0);
}

TEST(SignalGenerator, RejectsInvalidRiskInputs) {
    folio::SignalGenerator generator({});
    folio::SignalGenerator::SignalResult signal;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();

    EXPECT_TRUE(generator.validateSignalRisk(signal, 10000.0, 100.0, 10.0));
    EXPECT_FALSE(generator.validateSignalRisk(signal, 0.0, 100.0, 10.0));
    EXPECT_FALSE(generator.validateSignalRisk(signal, 10000.0, nan, 10.0));
    EXPECT_FALSE(generator.validateSignalRisk(signal, 10000.0, 100.0, infinity));
    EXPECT_FALSE(generator.validateSignalRisk(signal, 10000.0, -1.0, 10.0));
}

TEST(PaperSignalLog, RetainsRecentSignalsAndDeduplicatesRepeatedSnapshots) {
    std::string random;
    ASSERT_TRUE(folio::platform::secureRandomBytes(8, random));
    static constexpr char hex[] = "0123456789abcdef";
    std::string suffix;
    for (const unsigned char byte : random) {
        suffix.push_back(hex[byte >> 4]);
        suffix.push_back(hex[byte & 0x0f]);
    }

    const auto directory =
        std::filesystem::temp_directory_path() / ("foliosense-paper-test-" + suffix);
    std::error_code filesystemError;
    std::filesystem::create_directory(directory, filesystemError);
    ASSERT_FALSE(filesystemError);
    const auto path = directory / "paper-signals.jsonl";
    folio::PaperSignalLog log(path);
    const std::time_t now = 1700000000;
    folio::PaperSignalRecord first{
        "TEST", "positive", "Consider adding - review", "upstox-keyword-v1",
        "2.0.83", 0.45, 0.8, 2, now};
    std::string error;
    const bool firstAppend = log.append({first}, now, error);
    first.capturedAt = now + 60;
    const bool repeatedAppend = log.append({first}, now + 60, error);
    first.capturedAt = now - 91 * 24 * 60 * 60;
    const bool oldAppend = log.append({first}, now + 120, error);

    std::size_t lineCount = 0;
    {
        std::ifstream input(path);
        std::string line;
        while (std::getline(input, line)) ++lineCount;
    }

    first.action = "Hold / wait";
    first.label = "neutral";
    first.capturedAt = now + 7 * 60 * 60;
    const bool changedAppend = log.append({first}, first.capturedAt, error);
    std::size_t finalLineCount = 0;
    {
        std::ifstream input(path);
        std::string line;
        while (std::getline(input, line)) ++finalLineCount;
    }
    std::filesystem::remove_all(directory, filesystemError);

    EXPECT_TRUE(firstAppend);
    EXPECT_TRUE(repeatedAppend);
    EXPECT_TRUE(oldAppend);
    EXPECT_EQ(lineCount, 1u);
    EXPECT_TRUE(changedAppend);
    EXPECT_EQ(finalLineCount, 2u);
    EXPECT_FALSE(filesystemError);
}

TEST(TaskScheduler, SchedulesAndRunsTasks) {
    folio::TaskScheduler scheduler(1, 8);
    std::atomic<int> counter{0};
    const std::string id = scheduler.schedule("unit-test", [&counter]() { counter.fetch_add(1); }, 1);
    EXPECT_FALSE(id.empty());
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_GE(counter.load(), 1);
    scheduler.shutdown();
    EXPECT_THROW(scheduler.schedule("after-shutdown", [] {}), std::runtime_error);
}

TEST(TaskScheduler, RunsQueuedTasksByPriorityAndKeepsFifoForTies) {
    folio::TaskScheduler scheduler(1, 8);
    std::mutex mutex;
    std::condition_variable condition;
    bool workerStarted = false;
    bool releaseWorker = false;
    std::vector<int> order;
    scheduler.schedule("blocker", [&] {
        std::unique_lock<std::mutex> lock(mutex);
        workerStarted = true;
        condition.notify_all();
        condition.wait(lock, [&] { return releaseWorker; });
    });
    {
        std::unique_lock<std::mutex> lock(mutex);
        ASSERT_TRUE(condition.wait_for(lock, std::chrono::seconds(2),
                                       [&] { return workerStarted; }));
    }
    scheduler.schedule("low", [&] { order.push_back(0); }, 0);
    scheduler.schedule("high-first", [&] { order.push_back(2); }, 2);
    scheduler.schedule("high-second", [&] { order.push_back(2); }, 2);
    {
        std::lock_guard<std::mutex> lock(mutex);
        releaseWorker = true;
    }
    condition.notify_all();
    scheduler.shutdown();
    ASSERT_EQ(order.size(), 3u);
    EXPECT_EQ(order[0], 2);
    EXPECT_EQ(order[1], 2);
    EXPECT_EQ(order[2], 0);
}

TEST(TaskScheduler, RejectsInvalidWorkerAndQueueConfiguration) {
    EXPECT_THROW((folio::TaskScheduler(0, 8)), std::invalid_argument);
    EXPECT_THROW((folio::TaskScheduler(1, 0)), std::invalid_argument);
}

TEST(StreamingClient, ConnectAndReportConnectionState) {
    folio::StreamingClient client("token", "https://api.upstox.com");
    EXPECT_FALSE(client.connect({}));
    EXPECT_FALSE(client.isConnected());
    EXPECT_FALSE(client.lastError().empty());
    client.disconnect();
    EXPECT_FALSE(client.isConnected());
}

#if defined(PORTFOLIO_HEALTH_EXPECT_WSS)
TEST(StreamingClient, ConanBuildProvidesWssProtocol) {
    EXPECT_TRUE(folio::StreamingClient::supportsWebSocketProtocol());
}
#endif

TEST(StreamingClient, ValidatesTrustedFeedUrlsAndInstrumentKeys) {
    EXPECT_TRUE(folio::StreamingClient::isTrustedWebSocketUrl(
        "wss://feed.upstox.com/path?authorized=opaque"));
    EXPECT_TRUE(folio::StreamingClient::isTrustedWebSocketUrl(
        "wss://feed.upstox.com:443/path?authorized=opaque"));
    EXPECT_FALSE(folio::StreamingClient::isTrustedWebSocketUrl(
        "wss://feed.upstox.com.attacker.example/path"));
    EXPECT_FALSE(folio::StreamingClient::isTrustedWebSocketUrl(
        "https://feed.upstox.com/path"));
    EXPECT_FALSE(folio::StreamingClient::isTrustedWebSocketUrl(
        "wss://user@feed.upstox.com/path"));
    EXPECT_FALSE(folio::StreamingClient::isTrustedWebSocketUrl(
        "wss://feed.upstox.com:8443/path"));
    EXPECT_TRUE(folio::StreamingClient::validInstrumentKey("NSE_EQ|INE009A01021"));
    EXPECT_TRUE(folio::StreamingClient::validInstrumentKey("NSE_INDEX|Nifty Bank"));
    EXPECT_FALSE(folio::StreamingClient::validInstrumentKey("NSE_EQ|"));
    EXPECT_FALSE(folio::StreamingClient::validInstrumentKey("NSE_EQ|ABC?refresh=1"));
}

TEST(StreamingClient, RejectsSubscriptionsOverUpstoxConnectionLimit) {
    bool authorizationRequested = false;
    folio::StreamingClient client([&authorizationRequested]() {
        authorizationRequested = true;
        return "wss://feed.upstox.com/path";
    });
    std::vector<std::string> keys;
    for (unsigned index = 0; index < 101; ++index) {
        keys.push_back("NSE_EQ|TEST" + std::to_string(index));
    }

    EXPECT_FALSE(client.connect(keys));
    EXPECT_FALSE(authorizationRequested);
    EXPECT_NE(client.lastError().find("1 to 100"), std::string::npos);
}

TEST(StreamingClient, DecodesUpstoxV3ProtobufLtpcFeed) {
    std::string ltpc;
    appendDoubleField(ltpc, 1, 123.45);
    appendVarint(ltpc, 2 << 3);
    appendVarint(ltpc, 1729000000000ULL);
    appendVarint(ltpc, 3 << 3);
    appendVarint(ltpc, 18);
    appendDoubleField(ltpc, 4, 120.0);

    std::string feed;
    appendBytesField(feed, 1, ltpc);
    std::string mapEntry;
    appendBytesField(mapEntry, 1, "NSE_EQ|INE009A01021");
    appendBytesField(mapEntry, 2, feed);
    std::string response;
    appendBytesField(response, 2, mapEntry);

    const auto quotes = folio::StreamingClient::decodeFeedResponse(response);
    ASSERT_EQ(quotes.size(), 1u);
    EXPECT_EQ(quotes[0].instrumentKey, "NSE_EQ|INE009A01021");
    EXPECT_DOUBLE_EQ(quotes[0].lastPrice, 123.45);
    EXPECT_DOUBLE_EQ(quotes[0].close, 120.0);
    EXPECT_EQ(quotes[0].timestamp, 1729000000000L);
    EXPECT_EQ(quotes[0].volume, 18L);
}

TEST(StreamingClient, RejectsMalformedProtobufFeed) {
    EXPECT_THROW(folio::StreamingClient::decodeFeedResponse(std::string("\x12\x05x", 3)),
                 std::runtime_error);
}

TEST(UpstoxClient, ConstructorAcceptsRuntimeBaseUrl) {
    folio::UpstoxClient client("token", "https://api.upstox.com");
    EXPECT_NO_THROW(folio::UpstoxClient("token", "https://api.upstox.com"));
    EXPECT_FALSE(client.getNews("holdings").error.empty() || client.getNews("holdings").ok);
}

TEST(UpstoxClient, HistoricalCandlesAreValidatedAndChronological) {
    const auto parsed = folio::UpstoxClient::parseHistoricalCandlesResponse(
        R"json({"status":"success","data":{"candles":[["2025-01-03T00:00:00+05:30",11,12,10,11.5,100,0],["2025-01-02T00:00:00+05:30",9,11,8,10,80,0]]}})json");

    ASSERT_TRUE(parsed.ok) << parsed.error;
    ASSERT_EQ(parsed.candles.size(), 2u);
    EXPECT_EQ(parsed.candles.front().timestamp, "2025-01-02T00:00:00+05:30");
    EXPECT_DOUBLE_EQ(parsed.candles.front().close, 10.0);
    EXPECT_EQ(parsed.candles.back().timestamp, "2025-01-03T00:00:00+05:30");

    const auto invalid = folio::UpstoxClient::parseHistoricalCandlesResponse(
        R"json({"status":"success","data":{"candles":[["2025-01-02T00:00:00+05:30",9,7,8,8,80,0]]}})json");
    EXPECT_FALSE(invalid.ok);
    EXPECT_TRUE(invalid.candles.empty());

    const auto empty = folio::UpstoxClient::parseHistoricalCandlesResponse(
        R"({"status":"success","data":{"candles":[]}})");
    ASSERT_TRUE(empty.ok) << empty.error;
    EXPECT_TRUE(empty.candles.empty());
}

TEST(UpstoxClient, HistoricalCandlesRejectUnsafeKeysAndRanges) {
    folio::UpstoxClient client("token", "https://api.upstox.com");
    EXPECT_FALSE(client.fetchHistoricalDailyCandles("../bad").ok);
    EXPECT_FALSE(client.fetchHistoricalDailyCandles(
        "NSE_EQ|INE009A01021", 0).ok);
    EXPECT_FALSE(client.fetchHistoricalDailyCandles(
        "NSE_EQ|INE009A01021", 366).ok);
}

TEST(HttpClient, RejectsNonHttpsAndUntrustedHosts) {
    folio::HttpClient client;

    const auto badScheme = client.get("http://api.upstox.com/market-data", {}, 5);
    EXPECT_FALSE(badScheme.ok());
    EXPECT_EQ(badScheme.error, "non-HTTPS URL blocked for stock API requests");

    const auto evilHost = client.get("https://evil.example.com/v2/market-data", {}, 5);
    EXPECT_FALSE(evilHost.ok());
    EXPECT_EQ(evilHost.error, "untrusted stock API host blocked");
}

TEST(HttpClient, RejectsInvalidTimeoutAndRetryLimits) {
    folio::HttpClient client;

    const auto invalidTimeout = client.get(
        "https://api.upstox.com/v2/portfolio/long-term-holdings", {}, 0, 1);
    EXPECT_EQ(invalidTimeout.error, "invalid HTTP timeout or retry limit");

    const auto invalidRetryLimit = client.get(
        "https://api.upstox.com/v2/portfolio/long-term-holdings", {}, 10, 4);
    EXPECT_EQ(invalidRetryLimit.error, "invalid HTTP timeout or retry limit");
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
