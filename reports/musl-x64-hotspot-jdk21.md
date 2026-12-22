---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 14:29:20 EST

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
| CPU Cores (start) | 72 |
| CPU Cores (end) | 72 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 9 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 57-72 cores)</summary>

```
1797967446 72
1797967451 72
1797967456 72
1797967461 72
1797967466 72
1797967471 72
1797967476 72
1797967481 72
1797967486 72
1797967491 63
1797967496 63
1797967501 66
1797967506 66
1797967511 66
1797967516 66
1797967521 57
1797967526 57
1797967531 57
1797967536 57
1797967541 57
```
</details>

---

