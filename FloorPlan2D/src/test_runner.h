#ifndef FLOORPLAN2D_TEST_RUNNER_H
#define FLOORPLAN2D_TEST_RUNNER_H

#include <string>
#include <vector>

namespace fp2d {

struct TestCaseResult {
    std::string label;
    bool passed;

    TestCaseResult() : label(""), passed(false) {}
    TestCaseResult(const std::string& l, bool p) : label(l), passed(p) {}
};

struct TestReport {
    std::string suiteName;
    std::vector<TestCaseResult> items;
    int passedCount;
    int totalCount;

    TestReport() : suiteName(""), passedCount(0), totalCount(0) {}

    void add(const std::string& label, bool passed) {
        items.push_back(TestCaseResult(label, passed));
        ++totalCount;
        if (passed) {
            ++passedCount;
        }
    }
};

TestReport runTransformTestSuite();
TestReport runClipIOTestSuite();
TestReport runQAAllTestSuite();
TestReport runAllTestSuites();

} // namespace fp2d

#endif // FLOORPLAN2D_TEST_RUNNER_H
