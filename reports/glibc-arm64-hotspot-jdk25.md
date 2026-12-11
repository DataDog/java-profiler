---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 08:03:42 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 10 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 20-30 cores)</summary>

```
1796993909 25
1796993914 25
1796993919 20
1796993924 20
1796993929 20
1796993934 20
1796993939 20
1796993944 20
1796993949 20
1796993954 20
1796993959 20
1796993964 30
1796993969 30
1796993974 30
1796993979 30
1796993984 30
1796993989 30
1796993994 30
1796993999 30
1796994004 30
```
</details>

---

