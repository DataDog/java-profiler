---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 07:34:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (5 unique values: 45-66 cores)</summary>

```
1797942522 49
1797942527 49
1797942532 49
1797942537 49
1797942542 49
1797942547 51
1797942552 51
1797942557 51
1797942562 51
1797942567 47
1797942572 47
1797942577 45
1797942582 45
1797942587 45
1797942592 45
1797942597 45
1797942602 45
1797942607 45
1797942612 66
1797942617 66
```
</details>

---

