---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 05:34:23 EST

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
| CPU Cores (start) | 91 |
| CPU Cores (end) | 96 |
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
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 91-96 cores)</summary>

```
1796812170 91
1796812175 91
1796812180 91
1796812185 91
1796812190 91
1796812195 91
1796812200 91
1796812205 91
1796812210 91
1796812215 94
1796812220 94
1796812225 94
1796812230 94
1796812235 94
1796812240 96
1796812245 96
1796812250 96
1796812255 96
1796812260 96
1796812265 96
```
</details>

---

