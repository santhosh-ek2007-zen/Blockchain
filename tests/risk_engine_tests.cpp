#include "test_framework.h"
#include "AmountRule.h"
#include "RecipientRule.h"
#include "RiskContext.h"
#include "RiskEngine.h"
#include "RiskExceptions.h"
#include "RiskReport.h"
#include "RiskRule.h"
#include "Transaction.h"
#include "VelocityRule.h"

#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

class ThrowingRule : public RiskRule {
public:
    RuleResult evaluate(const Transaction&, const RiskContext&) const override {
        throw std::runtime_error("boom");
    }
    std::string getName() const override {
        return "ThrowingRule";
    }
};

} // namespace

int main() {
    // 1. Polymorphic dispatch through RiskRule*
    {
        AmountRule amountRule(500, 25);
        VelocityRule velocityRule(2, 60, 25);
        RecipientRule recipientRule({"mallory"}, 60);

        std::vector<const RiskRule*> polyRules = {&amountRule, &velocityRule, &recipientRule};
        CHECK_EQ(polyRules[0]->getName(), std::string("AmountRule"));
        CHECK_EQ(polyRules[1]->getName(), std::string("VelocityRule"));
        CHECK_EQ(polyRules[2]->getName(), std::string("RecipientRule"));

        std::vector<Transaction> history = {
            Transaction("alice", "bob", 10, 1000),
            Transaction("alice", "bob", 10, 1010)
        };
        Transaction tx("alice", "mallory", 600, 1020);
        RiskContext ctx{history, tx.getTimestamp()};

        for (const RiskRule* r : polyRules) {
            RuleResult res = r->evaluate(tx, ctx);
            CHECK(res.triggered);
            CHECK(!res.reason.empty());
        }
    }

    // 2. Boundary checks on individual rules
    {
        AmountRule rule(1000, 30);
        std::vector<Transaction> emptyHist;
        RiskContext ctx{emptyHist, 2000};

        Transaction atThreshold("alice", "bob", 1000, 2000);
        RuleResult rAt = rule.evaluate(atThreshold, ctx);
        CHECK(!rAt.triggered);
        CHECK_EQ(rAt.score, 0);

        Transaction aboveThreshold("alice", "bob", 1001, 2000);
        RuleResult rAbove = rule.evaluate(aboveThreshold, ctx);
        CHECK(rAbove.triggered);
        CHECK_EQ(rAbove.score, 30);
        CHECK(!rAbove.reason.empty());
    }

    {
        // Window is (evaluationTime - 300, evaluationTime]
        VelocityRule vRule(3, 300, 30);
        std::vector<Transaction> hist = {
            Transaction("alice", "bob", 10, 1700), // exact lower bound: excluded
            Transaction("alice", "bob", 10, 1701), // included (1)
            Transaction("alice", "bob", 10, 1800), // included (2)
            Transaction("bob",   "carol", 10, 1900), // different sender: excluded
            Transaction("alice", "bob", 10, 2001)  // future: excluded
        };
        Transaction tx3("alice", "bob", 10, 2000); // 2 prior + 1 = 3 <= 3 (not triggered)
        RiskContext ctx{hist, tx3.getTimestamp()};
        RuleResult r3 = vRule.evaluate(tx3, ctx);
        CHECK(!r3.triggered);
        CHECK_EQ(r3.score, 0);

        // Add 3rd prior inside window -> 3 prior + 1 = 4 > 3 (triggered)
        hist.push_back(Transaction("alice", "bob", 10, 2000));
        Transaction tx4("alice", "bob", 10, 2000);
        RiskContext ctx4{hist, tx4.getTimestamp()};
        RuleResult r4 = vRule.evaluate(tx4, ctx4);
        CHECK(r4.triggered);
        CHECK_EQ(r4.score, 30);
        CHECK(!r4.reason.empty());
    }

    {
        RecipientRule recRule({"mallory"}, 60);
        std::vector<Transaction> emptyHist;
        RiskContext ctx{emptyHist, 1000};

        CHECK(!recRule.evaluate(Transaction("alice", "bob", 10, 1000), ctx).triggered);
        RuleResult hit = recRule.evaluate(Transaction("alice", "mallory", 10, 1000), ctx);
        CHECK(hit.triggered);
        CHECK_EQ(hit.score, 60);
        CHECK(!hit.reason.empty());

        recRule.updateWatchlist({"eve"});
        CHECK(!recRule.evaluate(Transaction("alice", "mallory", 10, 1000), ctx).triggered);
        CHECK(recRule.evaluate(Transaction("alice", "eve", 10, 1000), ctx).triggered);
    }

    // 3. Default-config outcomes and ruleResults completeness
    {
        RiskConfig cfg;
        cfg.watchlist.insert("mallory");
        RiskEngine engine(cfg);
        CHECK_EQ(engine.getRuleCount(), static_cast<std::size_t>(3));

        std::vector<Transaction> hist;

        // Nothing triggered -> APPROVED (0)
        Transaction cleanTx("alice", "bob", 100, 1000);
        RiskAssessment aClean = engine.evaluate(cleanTx, RiskContext{hist, cleanTx.getTimestamp()});
        CHECK(aClean.decision == RiskDecision::APPROVED);
        CHECK_EQ(aClean.totalScore, 0);
        CHECK_EQ(aClean.ruleResults.size(), static_cast<std::size_t>(3));

        // Amount alone (30) -> FLAGGED
        Transaction bigTx("alice", "bob", 1500, 1005);
        RiskAssessment aBig = engine.evaluate(bigTx, RiskContext{hist, bigTx.getTimestamp()});
        CHECK(aBig.decision == RiskDecision::FLAGGED);
        CHECK_EQ(aBig.totalScore, 30);
        CHECK_EQ(aBig.ruleResults.size(), static_cast<std::size_t>(3));

        // Velocity alone (30) -> FLAGGED
        std::vector<Transaction> threePrior = {
            Transaction("carol", "bob", 10, 1000),
            Transaction("carol", "bob", 10, 1010),
            Transaction("carol", "bob", 10, 1020)
        };
        Transaction fastTx("carol", "bob", 10, 1030);
        RiskAssessment aFast = engine.evaluate(fastTx, RiskContext{threePrior, fastTx.getTimestamp()});
        CHECK(aFast.decision == RiskDecision::FLAGGED);
        CHECK_EQ(aFast.totalScore, 30);

        // Amount + Velocity (60) -> REJECTED
        Transaction fastBigTx("carol", "bob", 2000, 1030);
        RiskAssessment aFastBig = engine.evaluate(fastBigTx, RiskContext{threePrior, fastBigTx.getTimestamp()});
        CHECK(aFastBig.decision == RiskDecision::REJECTED);
        CHECK_EQ(aFastBig.totalScore, 60);

        // Watchlisted receiver alone (60) -> REJECTED
        Transaction watchTx("alice", "mallory", 10, 1000);
        RiskAssessment aWatch = engine.evaluate(watchTx, RiskContext{hist, watchTx.getTimestamp()});
        CHECK(aWatch.decision == RiskDecision::REJECTED);
        CHECK_EQ(aWatch.totalScore, 60);

        // Deterministic RiskReport formatting
        RiskReport r1(watchTx.getTransactionId(), aWatch);
        RiskReport r2(watchTx.getTransactionId(), aWatch);
        CHECK_EQ(r1.toString(), r2.toString());
        CHECK(r1.toString().find("REJECTED") != std::string::npos);
    }

    // 4. Threshold boundary checks (flag and reject exact boundaries)
    {
        RiskConfig cfg;
        cfg.amountThreshold = 100;
        cfg.amountScore = 19;
        cfg.flagThreshold = 20;
        cfg.rejectThreshold = 60;
        RiskEngine engine(cfg);
        std::vector<Transaction> hist;

        // 19 < 20 -> APPROVED
        CHECK(engine.evaluate(Transaction("a", "b", 101, 1000), RiskContext{hist, 1000}).decision == RiskDecision::APPROVED);

        // 20 == flagThreshold -> FLAGGED
        cfg.amountScore = 20;
        engine.reconfigure(cfg);
        CHECK(engine.evaluate(Transaction("a", "b", 101, 1000), RiskContext{hist, 1000}).decision == RiskDecision::FLAGGED);

        // 59 < rejectThreshold -> FLAGGED
        cfg.amountScore = 59;
        engine.reconfigure(cfg);
        CHECK(engine.evaluate(Transaction("a", "b", 101, 1000), RiskContext{hist, 1000}).decision == RiskDecision::FLAGGED);

        // 60 == rejectThreshold -> REJECTED
        cfg.amountScore = 60;
        engine.reconfigure(cfg);
        CHECK(engine.evaluate(Transaction("a", "b", 101, 1000), RiskContext{hist, 1000}).decision == RiskDecision::REJECTED);
    }

    // 5. Empty rule set approves with score 0
    {
        RiskEngine emptyEngine(20, 60);
        CHECK_EQ(emptyEngine.getRuleCount(), static_cast<std::size_t>(0));
        std::vector<Transaction> hist;
        RiskAssessment a = emptyEngine.evaluate(Transaction("a", "b", 999999, 1000), RiskContext{hist, 1000});
        CHECK(a.decision == RiskDecision::APPROVED);
        CHECK_EQ(a.totalScore, 0);
        CHECK(a.ruleResults.empty());
    }

    // 6. Invalid configurations throw InvalidRiskConfiguration
    {
        RiskConfig bad;
        bad.flagThreshold = -1;
        CHECK_THROWS(RiskEngine{bad}, InvalidRiskConfiguration);

        bad = RiskConfig{};
        bad.flagThreshold = 60;
        bad.rejectThreshold = 60;
        CHECK_THROWS(RiskEngine{bad}, InvalidRiskConfiguration);

        bad = RiskConfig{};
        bad.flagThreshold = 70;
        bad.rejectThreshold = 60;
        CHECK_THROWS(RiskEngine{bad}, InvalidRiskConfiguration);

        bad = RiskConfig{};
        bad.amountThreshold = 0;
        CHECK_THROWS(RiskEngine{bad}, InvalidRiskConfiguration);

        bad = RiskConfig{};
        bad.velocityMax = 0;
        CHECK_THROWS(RiskEngine{bad}, InvalidRiskConfiguration);

        bad = RiskConfig{};
        bad.velocityWindowSecs = 0;
        CHECK_THROWS(RiskEngine{bad}, InvalidRiskConfiguration);

        bad = RiskConfig{};
        bad.recipientScore = -5;
        CHECK_THROWS(RiskEngine{bad}, InvalidRiskConfiguration);

        RiskEngine eng;
        CHECK_THROWS(eng.addRule(nullptr), InvalidRiskConfiguration);
    }

    // 7. Reconfigure failure preserves old config and rules (strong exception guarantee)
    {
        RiskConfig initial;
        initial.amountThreshold = 500;
        initial.amountScore = 25;
        initial.flagThreshold = 20;
        initial.rejectThreshold = 50;
        RiskEngine engine(initial);

        RiskConfig invalid;
        invalid.amountThreshold = 100;
        invalid.velocityWindowSecs = -10; // invalid
        invalid.flagThreshold = 10;
        invalid.rejectThreshold = 40;

        CHECK_THROWS(engine.reconfigure(invalid), InvalidRiskConfiguration);
        CHECK_EQ(engine.getFlagThreshold(), 20);
        CHECK_EQ(engine.getRejectThreshold(), 50);

        std::vector<Transaction> hist;
        // Amount 600 triggers old threshold 500 with old score 25 -> FLAGGED
        RiskAssessment a = engine.evaluate(Transaction("a", "b", 600, 1000), RiskContext{hist, 1000});
        CHECK_EQ(a.totalScore, 25);
        CHECK(a.decision == RiskDecision::FLAGGED);
    }

    // 8. Rule throwing wraps into RiskEvaluationError with rule name
    {
        RiskEngine engine(20, 60);
        engine.addRule(std::make_unique<ThrowingRule>());
        std::vector<Transaction> hist;
        bool caught = false;
        try {
            (void)engine.evaluate(Transaction("a", "b", 10, 1000), RiskContext{hist, 1000});
        } catch (const RiskEvaluationError& e) {
            caught = true;
            CHECK(std::string(e.what()).find("ThrowingRule") != std::string::npos);
        }
        CHECK(caught);
    }

    return testfw::finish();
}
