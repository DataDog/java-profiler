---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 11:40:33 EST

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
| CPU Cores (start) | 41 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 7 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1797352507 41
1797352512 41
1797352517 41
1797352522 41
1797352527 41
1797352532 41
1797352537 41
1797352542 41
1797352547 41
1797352552 41
1797352557 46
1797352562 46
1797352567 46
1797352572 46
1797352577 64
1797352582 64
1797352587 64
1797352592 64
1797352597 64
1797352602 64
```
</details>

---

