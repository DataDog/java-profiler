---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 16:49:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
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
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797457473 64
1797457478 64
1797457483 64
1797457488 64
1797457493 64
1797457498 64
1797457503 64
1797457508 64
1797457513 64
1797457518 64
1797457523 64
1797457528 64
1797457533 64
1797457538 64
1797457543 64
1797457548 64
1797457553 64
1797457558 64
1797457563 64
1797457568 64
```
</details>

---

