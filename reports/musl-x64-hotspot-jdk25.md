---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 01:18:21 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 46-55 cores)</summary>

```
1797487974 55
1797487979 55
1797487984 55
1797487989 55
1797487994 55
1797487999 46
1797488004 46
1797488009 46
1797488014 46
1797488019 46
1797488024 46
1797488029 46
1797488034 46
1797488039 46
1797488044 46
1797488049 46
1797488054 46
1797488059 46
1797488064 46
1797488069 55
```
</details>

---

