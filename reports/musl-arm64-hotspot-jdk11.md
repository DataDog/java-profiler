---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 12:00:16 EST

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
| CPU Samples | 99 |
| Sample Rate | 1.65/sec |
| Health Score | 103% |
| Threads | 8 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797958468 30
1797958473 30
1797958478 30
1797958483 30
1797958488 30
1797958493 30
1797958498 30
1797958503 30
1797958508 30
1797958513 30
1797958518 30
1797958524 30
1797958529 30
1797958534 30
1797958539 30
1797958544 30
1797958549 30
1797958554 30
1797958559 30
1797958564 30
```
</details>

---

