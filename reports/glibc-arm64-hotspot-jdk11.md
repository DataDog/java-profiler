---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:31:24 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 105 |
| Sample Rate | 1.75/sec |
| Health Score | 109% |
| Threads | 12 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1008 |
| Sample Rate | 16.80/sec |
| Health Score | 1050% |
| Threads | 9 |
| Allocations | 502 |

<details>
<summary>CPU Timeline (4 unique values: 47-59 cores)</summary>

```
1796642737 54
1796642742 59
1796642747 59
1796642752 59
1796642757 59
1796642762 59
1796642767 59
1796642772 59
1796642777 59
1796642782 59
1796642787 52
1796642792 52
1796642797 52
1796642802 52
1796642807 52
1796642812 52
1796642817 52
1796642822 52
1796642827 52
1796642832 52
```
</details>

---

