---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 09:04:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 50 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 45-50 cores)</summary>

```
1796824781 50
1796824786 50
1796824791 50
1796824796 50
1796824801 50
1796824806 50
1796824811 50
1796824816 50
1796824821 50
1796824826 50
1796824831 50
1796824836 50
1796824841 50
1796824846 50
1796824851 50
1796824856 48
1796824861 48
1796824866 50
1796824871 50
1796824876 48
```
</details>

---

