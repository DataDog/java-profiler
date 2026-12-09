---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 19:45:06 EST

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
| CPU Cores (start) | 35 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 11 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 30-41 cores)</summary>

```
1796776802 35
1796776807 35
1796776812 35
1796776817 35
1796776822 35
1796776827 37
1796776832 37
1796776837 32
1796776842 32
1796776847 30
1796776852 30
1796776857 30
1796776862 30
1796776867 30
1796776872 30
1796776877 30
1796776882 32
1796776887 32
1796776892 32
1796776897 32
```
</details>

---

