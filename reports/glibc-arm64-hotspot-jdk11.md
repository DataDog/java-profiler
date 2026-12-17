---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 07:27:03 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 52 |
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
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (3 unique values: 52-64 cores)</summary>

```
1797510227 59
1797510232 59
1797510237 59
1797510242 59
1797510247 59
1797510252 59
1797510257 59
1797510262 59
1797510267 64
1797510272 64
1797510277 64
1797510282 64
1797510287 64
1797510292 64
1797510297 64
1797510302 64
1797510307 64
1797510312 52
1797510317 52
1797510322 52
```
</details>

---

