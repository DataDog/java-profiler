---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 20:04:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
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
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797469237 32
1797469242 32
1797469247 32
1797469252 32
1797469258 32
1797469263 32
1797469268 32
1797469273 32
1797469278 32
1797469283 32
1797469288 32
1797469293 32
1797469298 32
1797469303 32
1797469308 32
1797469313 32
1797469318 32
1797469323 32
1797469328 32
1797469333 32
```
</details>

---

