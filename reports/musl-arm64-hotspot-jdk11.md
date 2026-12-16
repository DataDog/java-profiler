---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 16:49:32 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797457469 64
1797457474 64
1797457479 64
1797457484 64
1797457489 64
1797457494 64
1797457499 64
1797457504 64
1797457509 64
1797457514 64
1797457519 64
1797457524 64
1797457529 64
1797457534 64
1797457539 64
1797457544 64
1797457549 64
1797457554 64
1797457559 64
1797457564 64
```
</details>

---

