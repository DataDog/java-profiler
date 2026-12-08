---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 15:10:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 40 |
| Sample Rate | 0.67/sec |
| Health Score | 42% |
| Threads | 10 |
| Allocations | 30 |

<details>
<summary>CPU Timeline (2 unique values: 62-64 cores)</summary>

```
1796760406 62
1796760411 62
1796760416 62
1796760421 62
1796760426 62
1796760431 62
1796760436 62
1796760441 62
1796760446 62
1796760451 62
1796760456 62
1796760461 62
1796760466 62
1796760471 64
1796760476 64
1796760481 64
1796760486 64
1796760491 64
1796760496 64
1796760501 64
```
</details>

---

