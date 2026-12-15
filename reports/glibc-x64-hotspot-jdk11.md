---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 11:17:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 43 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 8 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (4 unique values: 43-56 cores)</summary>

```
1797351002 43
1797351007 43
1797351012 43
1797351017 43
1797351022 43
1797351027 43
1797351032 43
1797351037 43
1797351042 45
1797351047 45
1797351052 53
1797351057 53
1797351062 53
1797351067 53
1797351072 53
1797351077 53
1797351082 53
1797351087 53
1797351093 53
1797351098 53
```
</details>

---

