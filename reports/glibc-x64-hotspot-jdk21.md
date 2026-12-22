---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 09:26:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (4 unique values: 48-73 cores)</summary>

```
1797949265 48
1797949270 48
1797949275 48
1797949280 48
1797949285 48
1797949290 48
1797949295 48
1797949300 48
1797949305 48
1797949310 52
1797949315 52
1797949320 52
1797949325 52
1797949330 52
1797949335 52
1797949340 52
1797949345 52
1797949351 52
1797949356 52
1797949361 52
```
</details>

---

