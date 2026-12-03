/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

import {describe, beforeAll, afterAll, it, expect} from 'deccjsunit/index'
import fileuri from '@ohos.file.fileuri'
import deviceInfo from '@ohos.deviceInfo'

describe('FileShareJSTest', function () {
    beforeAll(async function () {
        console.info('beforeAll');
    })

    afterAll(async function () {
        console.info('afterAll');
    })

    /**
     * @tc.name:      is_remote_uri_test_001
     * @tc.desc:      it is a remote URI test
     * @tc.type:      FUNC test
     * @tc.require:   issueI#I9010V
     */
    it('is_remote_uri_test_001', 0, async function () {
        console.info(`is_remote_uri_test_001 start`);
        try {
            let uri = "file://com.demo.a/data/storage/el2/distributedfiles/.remote_share/data/haps/entry/files/1.txt";
            uri += "?networkid=64799ecdf70788e396f454ff4a6e6ae4b09e20227c39c21f6e67a2aacbcef7b9";
            let fileUriObject = new fileuri.FileUri(uri);
            let ret = fileUriObject.isRemoteUri();
            expect(ret).assertTrue();
        } catch (error) {
            console.error(`IsRemoteUri Judge failed because: ${JSON.stringify(error)}`);
            expect(false).assertTrue();
        }
        console.info(`is_remote_uri_test_001 end`);
    })

    /**
     * @tc.name:      is_remote_uri_test_002
     * @tc.desc:      it is not a remote URI test
     * @tc.type:      FUNC test
     * @tc.require:   issueI#I9010V
     */
    it('is_remote_uri_test_002', 0, async function () {
        console.info(`is_remote_uri_test_002 start`);
        try {
            let uri = "file://com.demo.a/data/storage/el2/distributedfiles/.remote_share/data/haps/entry/files/2.txt";
            let fileUriObject = new fileuri.FileUri(uri);
            let ret = fileUriObject.isRemoteUri();
            console.log(`IsRemoteUri Judge result: ${JSON.stringify(ret)}`);
            expect(ret == false).assertTrue();
        } catch (error) {
            console.error(`IsRemoteUri Judge failed because: ${JSON.stringify(error)}`);
            expect(false).assertTrue();
        }
        console.info(`is_remote_uri_test_002 end`);
    })

    /**
     * @tc.name:      get_path_from_uri_test_001
     * @tc.desc:      get path from uri with same app test
     * @tc.type:      FUNC test
     * @tc.require:   issueI#I9010V
     */
    it('get_path_from_uri_test_001', 0, async function () {
        console.info(`get_path_from_uri_test_001 start`);
        try {
            let uri = "file://ohos.file.fileuri.test/data/storage/el2/base/files/getpathtest001.txt";
            let resultPath = "/data/storage/el2/base/files/getpathtest001.txt";
            let fileUriObject = new fileuri.FileUri(uri);
            let realPath = fileUriObject.path;
            console.info(`getPathFromUri success: ${JSON.stringify(realPath)}`);
            expect(resultPath === realPath).assertTrue();
        } catch (error) {
            console.error(`getPathFromUri failed:${JSON.stringify(error)}`);
            expect(false).assertTrue();
        }
        console.info(`get_path_from_uri_test_001 end`);
    })

    /**
     * @tc.name:      get_path_from_uri_test_002
     * @tc.desc:      get path from uri with different app test
     * @tc.type:      FUNC test
     * @tc.require:   issueI#I9010V
     */
    it('get_path_from_uri_test_002', 0, async function () {
        console.info(`get_path_from_uri_test_002 start`);
        try {
            let uri = "file://com.example.filesharea/data/storage/el2/base/files/getpathtest002.txt";
            let resultSharePath = "/data/storage/el2/share/r/com.example.filesharea/data/storage/el2/base/files/getpathtest002.txt";
            let resultPath = "/storage/Users/currentUser/appdata/el2/base/com.example.filesharea/files/getpathtest002.txt";
            let fileUriObject = new fileuri.FileUri(uri);
            let realPath = fileUriObject.path;
            console.info(`getPathFromUri success: ${JSON.stringify(realPath)}`);
            expect(resultSharePath === realPath || realPath === resultPath).assertTrue();
        } catch (error) {
            console.error(`getPathFromUri failed:${JSON.stringify(error)}`);
            expect(false).assertTrue();
        }
        console.info(`get_path_from_uri_test_002 end`);
    })

    /**
     * @tc.name:      get_path_from_uri_test_003
     * @tc.desc:      get path from uri with different app test
     * @tc.type:      FUNC test
     * @tc.require:   issueI#I9010V
     */
    it('get_path_from_uri_test_003', 0, async function () {
        console.info(`get_path_from_uri_test_003 start`);
        try {
            let uri = "file://com.example.demo/data/storage/el2/base/files/test002.txt";
            let resultSharePath = "/data/storage/el2/share/r/com.example.demo/data/storage/el2/base/files/test002.txt";
            let resultPath = "/storage/Users/currentUser/appdata/el2/base/com.example.demo/files/test002.txt";
            let fileUriObject = new fileuri.FileUri(uri);
            let realPath = fileUriObject.path;
            console.info(`getPathFromUri success: ${JSON.stringify(realPath)}`);
            expect(resultSharePath === realPath || realPath === resultPath).assertTrue();
        } catch (error) {
            console.error(`getPathFromUri failed:${JSON.stringify(error)}`);
            expect(false).assertTrue();
        }
        console.info(`get_path_from_uri_test_003 end`);
    })

    /**
     * @tc.name:      get_uri_from_path_with_ext_name_test_001
     * @tc.desc:      getUriFromPathWithExtName with wrong number of arguments should throw
     * @tc.type:      FUNC test
     * @tc.require:   issue#1839
     */
    it('get_uri_from_path_with_ext_name_test_001', 0, async function () {
        console.info(`get_uri_from_path_with_ext_name_test_001 start`);
        let hasThrown = false;
        try {
            fileuri.getUriFromPathWithExtName('/data/storage/el2/base/files/fuzz001.txt');
        } catch (error) {
            hasThrown = true;
            console.info(`throw as expected: ${JSON.stringify(error.code)}`);
        }
        expect(hasThrown).assertTrue();
        console.info(`get_uri_from_path_with_ext_name_test_001 end`);
    })

    /**
     * @tc.name:      get_uri_from_path_with_ext_name_test_002
     * @tc.desc:      getUriFromPathWithExtName with non-string path should throw
     * @tc.type:      FUNC test
     * @tc.require:   issue#1839
     */
    it('get_uri_from_path_with_ext_name_test_002', 0, async function () {
        console.info(`get_uri_from_path_with_ext_name_test_002 start`);
        let hasThrown = false;
        try {
            fileuri.getUriFromPathWithExtName(123, 'com.example.ext');
        } catch (error) {
            hasThrown = true;
            console.info(`throw as expected: ${JSON.stringify(error.code)}`);
        }
        expect(hasThrown).assertTrue();
        console.info(`get_uri_from_path_with_ext_name_test_002 end`);
    })

    /**
     * @tc.name:      get_uri_from_path_with_ext_name_test_003
     * @tc.desc:      getUriFromPathWithExtName with a path already in uri form returns it unchanged,
     *                extensionName is ignored for such input
     * @tc.type:      FUNC test
     * @tc.require:   issue#1839
     */
    it('get_uri_from_path_with_ext_name_test_003', 0, async function () {
        console.info(`get_uri_from_path_with_ext_name_test_003 start`);
        try {
            let path = 'file://docs/storage/Users/currentUser/test.txt';
            let uri = fileuri.getUriFromPathWithExtName(path, 'com.example.ext');
            expect(uri === path).assertTrue();
        } catch (error) {
            console.error(`getUriFromPathWithExtName failed: ${JSON.stringify(error)}`);
            expect(false).assertTrue();
        }
        console.info(`get_uri_from_path_with_ext_name_test_003 end`);
    })

    /**
     * @tc.name:      get_uri_from_path_with_ext_name_test_004
     * @tc.desc:      getUriFromPathWithExtName with an empty extensionName converts a
     *                /storage/ path into a docs uri
     * @tc.type:      FUNC test
     * @tc.require:   issue#1839
     */
    it('get_uri_from_path_with_ext_name_test_004', 0, async function () {
        console.info(`get_uri_from_path_with_ext_name_test_004 start`);
        try {
            let uri = fileuri.getUriFromPathWithExtName('/storage/Users/currentUser/test004.txt', '');
            expect(uri === 'file://docs/storage/Users/currentUser/test004.txt').assertTrue();
        } catch (error) {
            console.error(`getUriFromPathWithExtName failed: ${JSON.stringify(error)}`);
            expect(false).assertTrue();
        }
        console.info(`get_uri_from_path_with_ext_name_test_004 end`);
    })

    /**
     * @tc.name:      get_uri_from_path_with_ext_name_test_005
     * @tc.desc:      getUriFromPathWithExtName with a non installed extensionName fails on the
     *                bundle manager query, an empty result leads to an exception
     * @tc.type:      FUNC test
     * @tc.require:   issue#1839
     */
    it('get_uri_from_path_with_ext_name_test_005', 0, async function () {
        console.info(`get_uri_from_path_with_ext_name_test_005 start`);
        let hasThrown = false;
        try {
            fileuri.getUriFromPathWithExtName('/data/app/el2/100/base/files/test005.txt',
                'com.not.installed.ext');
        } catch (error) {
            hasThrown = true;
            console.info(`throw as expected: ${JSON.stringify(error.code)}`);
        }
        expect(hasThrown).assertTrue();
        console.info(`get_uri_from_path_with_ext_name_test_005 end`);
    })
});