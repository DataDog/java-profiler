---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 06:50:11 EST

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
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 13 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 46 |
| Sample Rate | 0.77/sec |
| Health Score | 48% |
| Threads | 12 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796989559 64
1796989564 64
1796989569 64
1796989574 64
1796989579 64
1796989584 64
1796989589 64
1796989594 64
1796989599 64
1796989604 64
1796989609 64
1796989614 64
1796989619 64
1796989624 64
1796989629 64
1796989634 64
1796989639 59
1796989644 59
1796989649 59
1796989654 59
```
</details>

---

