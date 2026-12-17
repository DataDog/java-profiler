---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 07:27:52 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 9 |
| Allocations | 52 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1797510243 42
1797510248 42
1797510253 42
1797510258 42
1797510263 42
1797510268 42
1797510273 42
1797510278 42
1797510283 42
1797510288 42
1797510293 42
1797510298 42
1797510303 42
1797510308 42
1797510313 42
1797510318 42
1797510323 42
1797510328 42
1797510333 42
1797510338 42
```
</details>

---

