---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 10:33:09 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 78-82 cores)</summary>

```
1796138992 78
1796138997 78
1796139002 78
1796139007 78
1796139012 78
1796139017 78
1796139022 78
1796139027 78
1796139032 78
1796139037 80
1796139042 80
1796139047 80
1796139052 80
1796139057 80
1796139062 80
1796139067 80
1796139072 80
1796139077 80
1796139082 80
1796139087 80
```
</details>

---

