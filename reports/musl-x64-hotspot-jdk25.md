---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 10:57:32 EST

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
| CPU Cores (start) | 65 |
| CPU Cores (end) | 52 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 63 |
| Sample Rate | 1.05/sec |
| Health Score | 66% |
| Threads | 7 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 52-65 cores)</summary>

```
1796745131 65
1796745136 62
1796745141 62
1796745146 62
1796745151 62
1796745156 54
1796745161 54
1796745166 54
1796745171 54
1796745176 54
1796745181 54
1796745186 54
1796745191 54
1796745196 54
1796745201 54
1796745206 54
1796745211 54
1796745216 54
1796745221 54
1796745226 52
```
</details>

---

