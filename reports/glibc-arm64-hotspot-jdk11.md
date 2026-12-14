---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:30:31 EST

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
| CPU Samples | 99 |
| Sample Rate | 1.65/sec |
| Health Score | 103% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 8 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797265517 64
1797265522 64
1797265527 64
1797265532 64
1797265537 64
1797265542 64
1797265547 64
1797265552 64
1797265557 64
1797265562 64
1797265567 64
1797265572 64
1797265577 64
1797265582 64
1797265587 64
1797265592 64
1797265597 64
1797265602 64
1797265607 64
1797265612 64
```
</details>

---

