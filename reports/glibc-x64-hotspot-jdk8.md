---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-18 05:53:38 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 147 |
| Sample Rate | 2.45/sec |
| Health Score | 153% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (7 unique values: 37-63 cores)</summary>

```
1797591002 41
1797591008 41
1797591013 41
1797591018 41
1797591023 41
1797591028 39
1797591033 39
1797591038 37
1797591043 37
1797591048 63
1797591053 63
1797591058 47
1797591063 47
1797591068 47
1797591073 47
1797591078 47
1797591083 49
1797591088 49
1797591093 49
1797591098 49
```
</details>

---

