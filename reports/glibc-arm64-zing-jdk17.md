---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-20 05:52:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 10 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 7 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 10-30 cores)</summary>

```
1797763750 25
1797763755 25
1797763760 25
1797763765 25
1797763770 25
1797763775 25
1797763780 25
1797763785 25
1797763790 25
1797763795 25
1797763800 25
1797763805 25
1797763810 25
1797763815 25
1797763820 30
1797763825 30
1797763830 30
1797763835 30
1797763840 30
1797763845 30
```
</details>

---

