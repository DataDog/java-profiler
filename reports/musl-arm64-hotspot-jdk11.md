---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 10:18:09 EST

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
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 10 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 8 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (4 unique values: 24-64 cores)</summary>

```
1797347575 46
1797347580 64
1797347585 64
1797347590 64
1797347595 64
1797347600 64
1797347605 64
1797347610 44
1797347615 44
1797347620 24
1797347625 24
1797347630 24
1797347635 24
1797347640 24
1797347645 24
1797347650 24
1797347655 24
1797347660 24
1797347665 24
1797347670 24
```
</details>

---

