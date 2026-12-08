---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 10:57:32 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 91 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 73-91 cores)</summary>

```
1796745140 76
1796745145 76
1796745150 76
1796745155 76
1796745160 76
1796745165 73
1796745170 73
1796745175 73
1796745180 73
1796745185 91
1796745190 91
1796745195 91
1796745200 91
1796745205 91
1796745210 91
1796745215 91
1796745220 91
1796745225 91
1796745230 91
1796745235 91
```
</details>

---

