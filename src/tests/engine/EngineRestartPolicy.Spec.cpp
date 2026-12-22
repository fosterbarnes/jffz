#include "pch.h"
#include <app/EngineRestartPolicy.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace std::chrono_literals;

namespace jffzUnitTests
{
    TEST_CLASS (EngineRestartPolicyUnitTests)
    {
        const EngineRestartPolicy::Clock::time_point m_start{ 1h };

        TEST_METHOD (WaitsLongerEachTimeThenGivesUp)
        {
            EngineRestartPolicy policy;
            for (const auto expected : EngineRestartPolicy::Delays)
            {
                const auto delay = policy.OnStopped(m_start);
                Assert::IsTrue(delay.has_value());
                Assert::IsTrue(expected == *delay);
            }
            Assert::IsFalse(policy.OnStopped(m_start).has_value());
            Assert::IsFalse(policy.OnStopped(m_start + 1min).has_value());
        }

        TEST_METHOD (OldStopsAreForgotten)
        {
            EngineRestartPolicy policy;
            for (int i = 0; i < 100; i++)
            {
                const auto delay = policy.OnStopped(m_start + i * (EngineRestartPolicy::Window + 1s));
                Assert::IsTrue(delay.has_value());
                Assert::IsTrue(EngineRestartPolicy::Delays.front() == *delay);
            }
        }
    };
}
