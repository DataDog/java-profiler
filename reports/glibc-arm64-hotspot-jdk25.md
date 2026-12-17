---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 19:24:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797466774 30
1797466779 30
1797466784 30
1797466789 30
1797466794 30
1797466799 30
1797466804 30
1797466809 30
1797466814 30
1797466819 30
1797466824 30
1797466829 30
1797466834 30
1797466839 30
1797466844 30
1797466849 30
1797466854 30
1797466859 30
1797466864 30
1797466869 30
```
</details>

---

