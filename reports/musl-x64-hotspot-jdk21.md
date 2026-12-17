---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 19:47:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 58 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 58-77 cores)</summary>

```
1797468183 58
1797468188 58
1797468193 58
1797468198 58
1797468203 58
1797468208 58
1797468213 58
1797468218 58
1797468223 60
1797468228 60
1797468233 77
1797468238 77
1797468243 77
1797468248 68
1797468253 68
1797468258 68
1797468263 68
1797468268 68
1797468273 68
1797468278 68
```
</details>

---

