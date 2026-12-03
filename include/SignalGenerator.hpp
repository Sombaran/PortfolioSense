#ifndef FOLIO_SIGNAL_GENERATOR_HPP
#define FOLIO_SIGNAL_GENERATOR_HPP

#include "TechnicalIndicators.hpp"
#include "MLModels.hpp"
#include <optional>
#include <string>
#include <vector>
#include <map>

namespace folio {

/**
 * @brief Trading signal generator combining multiple analysis sources.
 * 
 * Generates advisory Buy/Sell/Hold signals from available inputs:
 * - Technical indicator analysis (RSI, MACD, Bollinger Bands, etc.)
 * - Optional model predictions, only when a backend supplies valid results
 * - News sentiment scores
 * - Optional sector-relative strength supplied by the caller
 * 
 * All signals are advisory and require explicit user approval for execution.
 * 
 * Signals are heuristics and must not be treated as forecasts or orders.
 */
class SignalGenerator {
public:
    enum class Signal {
        BUY,      // Strong bullish setup
        SELL,     // Strong bearish setup
        HOLD,     // Neutral or conflicting signals
        WAIT      // Insufficient data or unclear setup
    };

    struct SignalResult {
        Signal action = Signal::HOLD;
        double confidence = 0.0;          // heuristic strength, 0–100; not probability
        double riskScore = 0.0;           // heuristic score, 0–100
        int daysToTarget = 0;             // Zero unless a supported forecast horizon exists
        double targetPrice = 0.0;         // Set only when a valid model forecast exists
        
        struct Factor {
            std::string name;
            double contribution = 0.0;    // -100 to +100
            std::string reason;
        };
        std::vector<Factor> contributingFactors;
        std::string summary;
    };

    struct SignalConfig {
        // Signal generation thresholds
        double buyConfidenceThreshold = 70.0;
        double sellConfidenceThreshold = 70.0;
        
        // Risk limits
        double maxPositionRisk = 2.0;     // Max % of portfolio
        double maxSectorConcentration = 20.0;  // Max % in one sector
        
        // Weights are renormalized over valid inputs only.
        double technicalWeight = 0.4;
        double mlWeight = 0.3;
        double sentimentWeight = 0.2;
        double riskWeight = 0.1;
        
        // Time parameters
        int minHoldingDays = 3;
        int maxHoldingDays = 30;
    };

    struct SignalInputs {
        double currentPrice = 0.0;
        std::optional<RsiResult> rsi;
        std::optional<MacdResult> macd;
        std::optional<BollingerBandsResult> bollinger;
        std::optional<StochasticResult> stochastic;
        std::optional<AtrResult> atr;
        std::optional<MLModels::TrendPrediction> mlTrend;
        std::optional<MLModels::PricePrediction> mlPrice;
        std::optional<double> sentimentScore;
        std::optional<double> sectorStrength;
    };

    /**
     * @brief Constructor with configuration.
     */
    explicit SignalGenerator(const SignalConfig& config);

    /**
     * @brief Generate trading signal for a symbol.
     * @param symbol Stock symbol.
     * @param currentPrice Latest market price.
     * @param rsiResult RSI indicator result (optional).
     * @param macdResult MACD indicator result (optional).
     * @param bollingerResult Bollinger Bands result (optional).
     * @param stochasticResult Stochastic result (optional).
     * @param atrResult ATR result (optional).
     * @param mlTrendResult ML trend prediction (optional).
     * @param mlPriceResult ML price prediction (optional).
     * @param sentimentScore News sentiment -100 (bearish) to +100 (bullish).
     * @param sectorStrength Sector relative strength -100 to +100.
     * @return Signal with confidence and contributing factors.
     */
    SignalResult generateSignal(
        const std::string& symbol,
        double currentPrice,
        const RsiResult* rsiResult = nullptr,
        const MacdResult* macdResult = nullptr,
        const BollingerBandsResult* bollingerResult = nullptr,
        const StochasticResult* stochasticResult = nullptr,
        const AtrResult* atrResult = nullptr,
        const MLModels::TrendPrediction* mlTrendResult = nullptr,
        const MLModels::PricePrediction* mlPriceResult = nullptr,
        std::optional<double> sentimentScore = std::nullopt,
        std::optional<double> sectorStrength = std::nullopt);

    /**
     * @brief Batch signal generation for multiple symbols.
     * @param symbols List of stock symbols.
     * @param inputs Map of symbol to typed, optional signal inputs.
     * @return Map of symbol to SignalResult.
     */
    std::map<std::string, SignalResult> generateSignalsBatch(
        const std::vector<std::string>& symbols,
        const std::map<std::string, SignalInputs>& inputs);

    // Kept temporarily for source compatibility; this legacy map can only
    // consume prices. Use the typed overload to pass indicator/model results.
    [[deprecated("Use the typed SignalInputs overload")]]
    std::map<std::string, SignalResult> generateSignalsBatch(
        const std::vector<std::string>& symbols,
        const std::map<std::string, std::pair<double, std::map<std::string, void*>>>& pricesAndData);

    /**
     * @brief Check if signal is within acceptable risk parameters.
     * @param signal The signal result to validate.
     * @param portfolioTotalValue Total portfolio value in INR.
     * @param positionValue Current position value in INR.
     * @param sectorExposure Current sector exposure in INR.
     * @return true if signal passes risk checks.
     */
    bool validateSignalRisk(const SignalResult& signal,
                            double portfolioTotalValue,
                            double positionValue,
                            double sectorExposure) const;

    /**
     * @brief Update signal configuration.
     */
    void setConfig(const SignalConfig& config);

    /**
     * @brief Get current configuration.
     */
    SignalConfig getConfig() const;

    /**
     * @brief Score individual technical indicator.
     * Returns -100 (bearish) to +100 (bullish).
     */
    double scoreRsi(const RsiResult& result) const;
    double scoreMacd(const MacdResult& result) const;
    double scoreBollingerBands(const BollingerBandsResult& result,
                                double currentPrice) const;
    double scoreStochastic(const StochasticResult& result) const;
    double scoreAtr(const AtrResult& result) const;

private:
    SignalConfig config_;

    // Helper methods
    double calculateConsensus(const std::vector<double>& scores,
                              const std::vector<double>& weights) const;
    
    std::string generateSummary(const SignalResult& result) const;
    
};

}  // namespace folio

#endif  // FOLIO_SIGNAL_GENERATOR_HPP
