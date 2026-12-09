---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:27:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 66 |
| Sample Rate | 1.10/sec |
| Health Score | 69% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 38-66 cores)</summary>

```
1796833201 66
1796833206 66
1796833211 66
1796833216 66
1796833221 66
1796833226 66
1796833231 66
1796833236 66
1796833241 66
1796833246 38
1796833251 38
1796833256 38
1796833261 38
1796833266 38
1796833271 38
1796833276 38
1796833281 38
1796833286 38
1796833291 38
1796833296 38
```
</details>

---

