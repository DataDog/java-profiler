---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 08:27:23 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 8 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797859418 64
1797859423 64
1797859428 64
1797859433 64
1797859438 64
1797859443 64
1797859448 64
1797859453 64
1797859458 64
1797859463 64
1797859468 64
1797859473 64
1797859478 64
1797859483 64
1797859488 64
1797859493 64
1797859498 64
1797859503 64
1797859508 64
1797859513 64
```
</details>

---

