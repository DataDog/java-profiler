---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 13:40:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 36 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 36-44 cores)</summary>

```
1796927737 36
1796927742 36
1796927747 36
1796927752 36
1796927757 36
1796927762 36
1796927767 36
1796927772 41
1796927777 41
1796927782 41
1796927787 41
1796927792 41
1796927797 41
1796927802 41
1796927807 41
1796927812 41
1796927817 41
1796927822 39
1796927827 39
1796927832 44
```
</details>

---

