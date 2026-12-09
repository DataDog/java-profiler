---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 10:01:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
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
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796827911 30
1796827916 30
1796827921 30
1796827926 30
1796827931 30
1796827936 30
1796827941 30
1796827946 30
1796827951 30
1796827956 30
1796827961 30
1796827966 30
1796827971 30
1796827976 30
1796827981 30
1796827986 30
1796827991 30
1796827996 30
1796828001 30
1796828006 30
```
</details>

---

