---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-22 10:43:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 48-69 cores)</summary>

```
1797953992 48
1797953997 57
1797954002 57
1797954007 48
1797954012 48
1797954017 48
1797954022 48
1797954027 48
1797954032 48
1797954037 48
1797954042 48
1797954047 48
1797954052 48
1797954057 48
1797954062 48
1797954067 50
1797954072 50
1797954077 48
1797954082 48
1797954087 48
```
</details>

---

