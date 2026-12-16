---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 17:56:46 EST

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
| CPU Cores (start) | 65 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 9 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 8 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 63-68 cores)</summary>

```
1797461525 65
1797461530 65
1797461535 65
1797461540 65
1797461545 65
1797461550 65
1797461555 65
1797461560 65
1797461565 65
1797461570 65
1797461575 65
1797461580 68
1797461585 68
1797461590 68
1797461595 63
1797461600 63
1797461605 63
1797461610 63
1797461615 63
1797461620 63
```
</details>

---

