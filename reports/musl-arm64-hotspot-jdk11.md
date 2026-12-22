---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 14:29:19 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 98 |
| Sample Rate | 1.63/sec |
| Health Score | 102% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 11 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797967455 46
1797967460 46
1797967465 46
1797967470 64
1797967475 64
1797967480 64
1797967485 64
1797967490 64
1797967495 64
1797967500 64
1797967505 64
1797967510 64
1797967515 64
1797967520 64
1797967525 64
1797967530 64
1797967535 64
1797967540 64
1797967545 64
1797967550 64
```
</details>

---

