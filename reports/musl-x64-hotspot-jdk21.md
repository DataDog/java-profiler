---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 14:58:34 EST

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
| CPU Cores (start) | 94 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 79-94 cores)</summary>

```
1796846054 94
1796846059 94
1796846064 94
1796846069 94
1796846074 82
1796846079 82
1796846084 84
1796846089 84
1796846094 84
1796846099 84
1796846104 84
1796846109 84
1796846114 84
1796846119 84
1796846124 84
1796846129 82
1796846134 82
1796846139 82
1796846144 82
1796846149 82
```
</details>

---

