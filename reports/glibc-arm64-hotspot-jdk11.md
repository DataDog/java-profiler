---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:30:17 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 36 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 232 |
| Sample Rate | 3.87/sec |
| Health Score | 242% |
| Threads | 9 |
| Allocations | 162 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 597 |
| Sample Rate | 9.95/sec |
| Health Score | 622% |
| Threads | 9 |
| Allocations | 540 |

<details>
<summary>CPU Timeline (4 unique values: 36-39 cores)</summary>

```
1796642697 39
1796642702 39
1796642707 39
1796642712 38
1796642717 38
1796642722 38
1796642727 38
1796642732 38
1796642737 38
1796642742 38
1796642747 38
1796642752 38
1796642757 38
1796642762 38
1796642767 38
1796642772 38
1796642777 38
1796642782 38
1796642787 38
1796642792 38
```
</details>

---

