---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 07:27:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 87 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 155 |
| Sample Rate | 2.58/sec |
| Health Score | 161% |
| Threads | 12 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 10 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 79-96 cores)</summary>

```
1797510201 87
1797510206 96
1797510211 96
1797510216 96
1797510221 96
1797510226 96
1797510231 96
1797510236 96
1797510241 96
1797510246 96
1797510251 96
1797510256 96
1797510261 96
1797510266 96
1797510271 96
1797510276 96
1797510281 79
1797510286 79
1797510291 79
1797510296 79
```
</details>

---

