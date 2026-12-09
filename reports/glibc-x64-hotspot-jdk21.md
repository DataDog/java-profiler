---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 10:23:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 74-94 cores)</summary>

```
1796829522 74
1796829527 74
1796829532 74
1796829537 74
1796829542 74
1796829547 92
1796829552 92
1796829557 92
1796829562 92
1796829567 92
1796829572 92
1796829577 94
1796829582 94
1796829587 94
1796829592 94
1796829597 94
1796829602 94
1796829607 94
1796829612 94
1796829617 94
```
</details>

---

