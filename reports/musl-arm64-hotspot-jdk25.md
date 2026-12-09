---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 09:04:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 52 |
| Sample Rate | 0.87/sec |
| Health Score | 54% |
| Threads | 11 |
| Allocations | 42 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 6 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (6 unique values: 31-56 cores)</summary>

```
1796824760 31
1796824765 31
1796824770 31
1796824775 56
1796824780 56
1796824785 46
1796824790 46
1796824795 46
1796824800 46
1796824805 49
1796824810 49
1796824815 49
1796824820 49
1796824825 44
1796824830 44
1796824835 44
1796824840 42
1796824845 42
1796824850 42
1796824855 42
```
</details>

---

