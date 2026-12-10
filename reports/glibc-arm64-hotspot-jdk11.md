---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:40:22 EST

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
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 10 |
| Allocations | 33 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796927737 64
1796927742 64
1796927747 64
1796927752 64
1796927757 64
1796927762 64
1796927767 64
1796927772 64
1796927777 64
1796927782 64
1796927787 64
1796927792 64
1796927797 64
1796927802 64
1796927807 64
1796927812 64
1796927817 64
1796927822 64
1796927827 64
1796927832 64
```
</details>

---

