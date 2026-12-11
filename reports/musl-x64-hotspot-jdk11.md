---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 10:43:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 7 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 47-73 cores)</summary>

```
1797003509 64
1797003514 64
1797003519 73
1797003524 73
1797003529 73
1797003534 73
1797003539 73
1797003544 73
1797003549 73
1797003554 73
1797003559 73
1797003564 73
1797003569 73
1797003574 73
1797003579 73
1797003584 73
1797003589 73
1797003594 73
1797003599 73
1797003604 73
```
</details>

---

