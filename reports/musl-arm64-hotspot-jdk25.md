---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 19:47:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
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
| CPU Samples | 52 |
| Sample Rate | 0.87/sec |
| Health Score | 54% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 6 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797468198 54
1797468203 54
1797468208 54
1797468213 54
1797468218 54
1797468223 54
1797468228 54
1797468233 54
1797468238 54
1797468243 54
1797468248 59
1797468253 59
1797468258 59
1797468263 59
1797468268 59
1797468273 59
1797468278 64
1797468283 64
1797468288 64
1797468293 64
```
</details>

---

