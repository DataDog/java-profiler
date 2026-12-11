---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 10:55:48 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (6 unique values: 60-67 cores)</summary>

```
1797004254 67
1797004259 65
1797004264 65
1797004269 65
1797004274 60
1797004279 60
1797004284 60
1797004289 64
1797004294 64
1797004299 66
1797004304 66
1797004309 66
1797004314 66
1797004319 66
1797004324 66
1797004329 66
1797004334 66
1797004339 66
1797004344 66
1797004349 66
```
</details>

---

