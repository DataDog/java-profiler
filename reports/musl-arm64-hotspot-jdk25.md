---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 08:03:44 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 12 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1796993890 54
1796993895 54
1796993900 54
1796993905 54
1796993910 54
1796993915 54
1796993920 54
1796993925 54
1796993930 54
1796993935 54
1796993940 54
1796993945 54
1796993950 54
1796993955 59
1796993960 59
1796993965 59
1796993970 59
1796993975 59
1796993980 59
1796993985 59
```
</details>

---

