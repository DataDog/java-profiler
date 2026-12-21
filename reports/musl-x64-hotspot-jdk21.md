---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 13:31:07 EST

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
| CPU Cores (start) | 65 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 12 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 65-74 cores)</summary>

```
1797877467 65
1797877472 65
1797877477 65
1797877482 65
1797877487 65
1797877492 65
1797877497 65
1797877502 67
1797877507 67
1797877512 72
1797877518 72
1797877523 72
1797877528 72
1797877533 72
1797877538 72
1797877543 72
1797877548 74
1797877553 74
1797877558 74
1797877563 74
```
</details>

---

