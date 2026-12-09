---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 09:04:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 11 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (2 unique values: 31-51 cores)</summary>

```
1796824811 31
1796824816 51
1796824821 51
1796824826 51
1796824831 51
1796824836 51
1796824841 51
1796824846 51
1796824851 51
1796824856 51
1796824861 51
1796824866 51
1796824871 51
1796824876 51
1796824881 51
1796824886 51
1796824891 51
1796824896 51
1796824901 51
1796824906 51
```
</details>

---

