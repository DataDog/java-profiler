---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-21 15:00:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 10 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797882997 54
1797883002 54
1797883007 54
1797883012 54
1797883017 54
1797883022 54
1797883027 59
1797883032 59
1797883037 59
1797883042 59
1797883047 59
1797883052 59
1797883057 59
1797883062 59
1797883067 64
1797883072 64
1797883077 64
1797883082 64
1797883087 64
1797883092 64
```
</details>

---

