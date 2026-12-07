---
layout: default
title: musl-arm64-openj9-jdk25
---

## musl-arm64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:27:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 89 |
| Sample Rate | 1.48/sec |
| Health Score | 92% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 322 |
| Sample Rate | 5.37/sec |
| Health Score | 336% |
| Threads | 13 |
| Allocations | 169 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796642543 64
1796642548 64
1796642553 64
1796642558 64
1796642563 64
1796642568 64
1796642573 64
1796642578 64
1796642583 64
1796642588 64
1796642593 64
1796642598 64
1796642603 64
1796642608 64
1796642613 64
1796642618 64
1796642623 64
1796642628 64
1796642633 64
1796642638 64
```
</details>

---

