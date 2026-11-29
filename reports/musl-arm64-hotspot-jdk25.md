---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-11-29 00:05:45 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 12 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 62-64 cores)</summary>

```
1795928538 64
1795928543 64
1795928548 64
1795928553 64
1795928558 64
1795928563 64
1795928568 62
1795928573 62
1795928578 62
1795928583 62
1795928588 62
1795928593 62
1795928598 62
1795928603 62
1795928608 62
1795928613 64
1795928618 64
1795928623 64
1795928628 64
1795928633 64
```
</details>

---

