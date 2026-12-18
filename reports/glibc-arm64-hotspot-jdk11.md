---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 04:56:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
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
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 11 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797587563 64
1797587568 64
1797587573 64
1797587578 64
1797587583 64
1797587588 64
1797587593 64
1797587598 64
1797587603 64
1797587608 64
1797587613 64
1797587618 64
1797587623 64
1797587628 64
1797587633 64
1797587638 64
1797587643 64
1797587648 64
1797587653 64
1797587658 64
```
</details>

---

