---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 10:27:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 75 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 148 |
| Sample Rate | 2.47/sec |
| Health Score | 154% |
| Threads | 12 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (2 unique values: 75-77 cores)</summary>

```
1797520862 75
1797520867 75
1797520872 75
1797520877 75
1797520882 75
1797520887 77
1797520892 77
1797520897 75
1797520902 75
1797520907 75
1797520912 75
1797520917 75
1797520922 75
1797520927 75
1797520932 75
1797520937 75
1797520942 75
1797520947 75
1797520952 75
1797520957 75
```
</details>

---

