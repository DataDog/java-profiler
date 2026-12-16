---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 00:03:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 8 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 10 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 44-64 cores)</summary>

```
1797397194 46
1797397199 46
1797397204 46
1797397209 46
1797397214 46
1797397219 46
1797397224 46
1797397229 46
1797397234 64
1797397239 64
1797397244 44
1797397249 44
1797397254 44
1797397259 44
1797397264 44
1797397269 44
1797397274 44
1797397279 44
1797397284 44
1797397289 44
```
</details>

---

