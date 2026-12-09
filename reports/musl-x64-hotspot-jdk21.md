---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 07:17:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1364 |
| Sample Rate | 22.73/sec |
| Health Score | 1421% |
| Threads | 14 |
| Allocations | 690 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1608 |
| Sample Rate | 26.80/sec |
| Health Score | 1675% |
| Threads | 17 |
| Allocations | 820 |

<details>
<summary>CPU Timeline (3 unique values: 58-69 cores)</summary>

```
1796818359 69
1796818364 69
1796818369 69
1796818374 69
1796818379 69
1796818384 61
1796818389 61
1796818394 61
1796818399 61
1796818404 61
1796818409 61
1796818414 61
1796818419 61
1796818424 61
1796818429 61
1796818434 61
1796818439 61
1796818444 61
1796818449 61
1796818454 61
```
</details>

---

