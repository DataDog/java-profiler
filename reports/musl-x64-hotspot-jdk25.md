---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 05:53:24 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 76 |
| Sample Rate | 1.27/sec |
| Health Score | 79% |
| Threads | 9 |
| Allocations | 37 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 10 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 85-96 cores)</summary>

```
1796986180 85
1796986185 85
1796986190 85
1796986195 85
1796986200 85
1796986205 85
1796986210 85
1796986215 85
1796986220 85
1796986225 85
1796986230 85
1796986235 96
1796986240 96
1796986245 96
1796986250 96
1796986255 96
1796986260 96
1796986265 96
1796986270 96
1796986275 96
```
</details>

---

