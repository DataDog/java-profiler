---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 10:21:25 EST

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
| CPU Cores (start) | 82 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (4 unique values: 70-82 cores)</summary>

```
1797002280 82
1797002285 82
1797002290 72
1797002295 72
1797002300 70
1797002305 70
1797002310 70
1797002315 70
1797002320 70
1797002325 70
1797002330 70
1797002335 70
1797002340 70
1797002345 70
1797002350 70
1797002355 70
1797002360 70
1797002365 70
1797002370 70
1797002375 70
```
</details>

---

