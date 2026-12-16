---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 15:26:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 66-87 cores)</summary>

```
1797452530 66
1797452535 66
1797452540 66
1797452545 85
1797452550 85
1797452555 85
1797452560 85
1797452565 85
1797452570 85
1797452575 85
1797452580 85
1797452585 85
1797452590 85
1797452595 85
1797452600 85
1797452605 85
1797452610 87
1797452615 87
1797452620 87
1797452625 87
```
</details>

---

