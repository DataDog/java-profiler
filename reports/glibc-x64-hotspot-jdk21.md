---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 04:56:51 EST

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
| CPU Cores (start) | 70 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 13 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 39-70 cores)</summary>

```
1797501184 70
1797501189 70
1797501194 70
1797501200 70
1797501205 70
1797501210 56
1797501215 56
1797501220 56
1797501225 56
1797501230 56
1797501235 56
1797501240 56
1797501245 56
1797501250 56
1797501255 56
1797501260 56
1797501265 56
1797501270 56
1797501275 56
1797501280 56
```
</details>

---

