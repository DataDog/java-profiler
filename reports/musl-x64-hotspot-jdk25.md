---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-03 13:18:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 79 |
| Sample Rate | 1.32/sec |
| Health Score | 82% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 34-51 cores)</summary>

```
1796321461 46
1796321466 46
1796321471 39
1796321476 39
1796321481 34
1796321486 34
1796321491 34
1796321496 51
1796321501 51
1796321506 34
1796321511 34
1796321516 34
1796321521 34
1796321526 34
1796321531 34
1796321536 34
1796321541 34
1796321546 34
1796321551 34
1796321556 34
```
</details>

---

