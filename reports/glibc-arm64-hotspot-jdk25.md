---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 09:03:10 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 49 |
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
| Threads | 11 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1796911125 59
1796911130 59
1796911135 59
1796911140 59
1796911145 59
1796911150 59
1796911155 59
1796911160 59
1796911165 59
1796911170 59
1796911175 64
1796911180 64
1796911185 64
1796911190 64
1796911195 64
1796911200 64
1796911205 64
1796911210 64
1796911215 64
1796911220 64
```
</details>

---

