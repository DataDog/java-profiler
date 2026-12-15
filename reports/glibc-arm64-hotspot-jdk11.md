---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 08:38:05 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797341602 30
1797341607 30
1797341612 30
1797341617 30
1797341622 30
1797341627 30
1797341632 30
1797341637 30
1797341642 30
1797341647 30
1797341652 30
1797341657 30
1797341662 30
1797341667 30
1797341672 30
1797341677 30
1797341682 30
1797341687 30
1797341692 30
1797341697 30
```
</details>

---

