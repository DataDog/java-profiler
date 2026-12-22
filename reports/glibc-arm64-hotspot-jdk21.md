---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 10:43:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 7 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797953992 32
1797953997 32
1797954002 32
1797954007 32
1797954012 32
1797954017 32
1797954022 32
1797954027 32
1797954032 32
1797954037 32
1797954042 32
1797954047 32
1797954052 32
1797954057 32
1797954062 32
1797954067 32
1797954072 32
1797954077 32
1797954082 32
1797954087 32
```
</details>

---

