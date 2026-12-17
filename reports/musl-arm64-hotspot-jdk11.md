---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 08:04:27 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797512426 30
1797512431 30
1797512436 30
1797512441 30
1797512446 30
1797512451 30
1797512456 30
1797512461 30
1797512466 30
1797512471 30
1797512476 30
1797512481 30
1797512486 30
1797512491 30
1797512496 30
1797512501 30
1797512506 30
1797512511 30
1797512516 30
1797512521 30
```
</details>

---

