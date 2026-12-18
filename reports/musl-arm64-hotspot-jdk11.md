---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 21:49:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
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
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 9 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797561920 30
1797561925 30
1797561930 30
1797561935 30
1797561940 30
1797561945 30
1797561950 30
1797561955 30
1797561960 30
1797561965 30
1797561970 30
1797561975 30
1797561980 30
1797561985 30
1797561990 30
1797561995 30
1797562000 30
1797562005 30
1797562010 30
1797562015 30
```
</details>

---

