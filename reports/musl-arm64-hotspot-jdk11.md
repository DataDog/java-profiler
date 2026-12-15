---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 06:22:54 EST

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
| CPU Cores (start) | 24 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 24-44 cores)</summary>

```
1797333453 24
1797333458 24
1797333463 24
1797333468 24
1797333473 24
1797333478 44
1797333483 44
1797333488 44
1797333493 44
1797333498 44
1797333503 44
1797333508 44
1797333513 44
1797333518 44
1797333523 44
1797333528 44
1797333533 44
1797333538 44
1797333543 24
1797333548 24
```
</details>

---

