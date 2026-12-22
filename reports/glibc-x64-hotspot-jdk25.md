---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 10:45:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 12 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 53-60 cores)</summary>

```
1797954057 53
1797954062 53
1797954067 53
1797954072 53
1797954077 53
1797954082 53
1797954087 53
1797954092 55
1797954097 55
1797954102 55
1797954107 55
1797954112 60
1797954117 60
1797954122 60
1797954127 60
1797954132 60
1797954137 60
1797954142 60
1797954147 60
1797954152 60
```
</details>

---

