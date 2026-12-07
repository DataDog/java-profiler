---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-06 20:30:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 21 |
| CPU Cores (end) | 19 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 11 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 7 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 17-21 cores)</summary>

```
1796606809 21
1796606814 21
1796606819 21
1796606824 21
1796606829 21
1796606834 21
1796606839 21
1796606844 21
1796606849 21
1796606854 21
1796606859 21
1796606864 19
1796606869 19
1796606874 19
1796606879 19
1796606884 17
1796606889 17
1796606894 17
1796606899 17
1796606904 19
```
</details>

---

